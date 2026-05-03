/*
 * src/tutorial/complex.c
 *
 ******************************************************************************
  This file contains routines that can be bound to a Postgres backend and
  called by the backend in the process of processing queries.  The calling
  format for these routines is dictated by Postgres architecture.
******************************************************************************/

#include "postgres.h"

#include "common/shortest_dec.h"
#include "fmgr.h"
#include "libpq/pqformat.h" /* needed for send/recv functions */
#include <math.h>

PG_MODULE_MAGIC;

typedef struct vector {
    char vl_len_[4];
    int32 n;
    float vl_dat[FLEXIBLE_ARRAY_MEMBER];

} vector;

/*****************************************************************************
 * Input/Output functions
 *****************************************************************************/

PG_FUNCTION_INFO_V1(vector_in);

static int32 is_valid_input(char *str) {
    char *cursor;
    char *end;
    char *token_start;
    bool has_value = false;
    bool first_value = true;
    int32 count = 0;
    size_t input_len;

    if (str == NULL)
        return -1;

    input_len = strlen(str);
    if (input_len < 2)
        return -1;

    if (str[0] != '{')
        return -1;

    end = str + input_len - 1;
    if (*end != '}')
        return -1;

    cursor = str + 1;
    for (char *scan = cursor; scan < end; scan++) {
        if (*scan != ' ') {
            has_value = true;
            break;
        }
    }

    if (!has_value)
        return -1;

    while (cursor < end) {
        if (first_value) {
            first_value = false;
        } else {
            if (*cursor != ',')
                return -1;
            cursor++;
        }

        token_start = cursor;
        strtof(cursor, &cursor);
        if (cursor == token_start)
            return -1;

        count++;
    }

    if (*cursor != '}')
        return -1;

    return count;
}

Datum vector_in(PG_FUNCTION_ARGS) {
    char *input_str;
    char *current_token;
    int32 elem_count;
    vector *vec;

    input_str = PG_GETARG_CSTRING(0);
    elem_count = is_valid_input(input_str);
    if (elem_count == -1)
        ereport(ERROR, (errcode(ERRCODE_INVALID_TEXT_REPRESENTATION)));

    vec = (vector *)palloc(VARHDRSZ + sizeof(int32) + sizeof(float) * elem_count);
    SET_VARSIZE(vec, VARHDRSZ + sizeof(int32) + sizeof(float) * elem_count);

    vec->n = elem_count;

    current_token = strchr(input_str, '{');
    current_token++;
    current_token = strtok(current_token, ",");
    for (int32 index = 0; current_token != NULL; index++) {
        vec->vl_dat[index] = strtof(current_token, &current_token);
        current_token = strtok(NULL, ",");
    }

    PG_RETURN_POINTER(vec);
}

PG_FUNCTION_INFO_V1(vector_out);

Datum vector_out(PG_FUNCTION_ARGS) {
    vector *vec = (vector *)PG_GETARG_POINTER(0);
    int32 total_len = 0;
    int32 write_pos = 0;
    int32 dimensions = vec->n;
    char *output;

    char decimal_buf[FLOAT_SHORTEST_DECIMAL_LEN + 1];

    total_len++;
    for (int32 index = 0; index < dimensions; index++) {
        if (index != 0)
            total_len++;
        total_len += float_to_shortest_decimal_bufn(vec->vl_dat[index], decimal_buf);
    }
    total_len++;

    output = (char *)palloc(sizeof(char) * (total_len + 1));
    output[write_pos++] = '{';
    for (int32 index = 0; index < dimensions; index++) {
        int32 decimal_len;

        if (index != 0)
            output[write_pos++] = ',';

        decimal_len = float_to_shortest_decimal_bufn(vec->vl_dat[index], decimal_buf);
        strcpy(output + write_pos, decimal_buf);
        write_pos += decimal_len;
    }
    output[write_pos++] = '}';
    output[write_pos] = '\0';

    PG_RETURN_CSTRING(output);
}

// /*****************************************************************************
//  * New Operators
//  *
//  * A practical Complex datatype would provide much more than this, of course.
//  *****************************************************************************/

PG_FUNCTION_INFO_V1(vector_dimension);

Datum vector_dimension(PG_FUNCTION_ARGS) {
    vector *vec = (vector *)PG_GETARG_POINTER(0);
    int32 dimensions = vec->n;

    PG_RETURN_INT32(dimensions);
}

PG_FUNCTION_INFO_V1(vector_l2_distance);

Datum vector_l2_distance(PG_FUNCTION_ARGS) {
    vector *left = (vector *)PG_GETARG_POINTER(0);
    vector *right = (vector *)PG_GETARG_POINTER(1);
    int32 dimensions;
    double squared_sum = 0.0;

    if (left->n != right->n)
        ereport(ERROR, (errcode(ERRCODE_INVALID_PARAMETER_VALUE)));

    dimensions = left->n;

    for (int32 index = 0; index < dimensions; index++) {
        double delta = left->vl_dat[index] - right->vl_dat[index];
        squared_sum += delta * delta;
    }

    PG_RETURN_FLOAT4(sqrt(squared_sum));
}

// vector_add function definition
PG_FUNCTION_INFO_V1(vector_add);
Datum vector_add(PG_FUNCTION_ARGS) {
    vector *left = (vector *)PG_GETARG_POINTER(0);
    vector *right = (vector *)PG_GETARG_POINTER(1);
    vector *sum_vec;
    int32 dimensions;

    if (left->n != right->n)
        ereport(ERROR, (errcode(ERRCODE_INVALID_PARAMETER_VALUE)));

    dimensions = left->n;
    sum_vec = (vector *)palloc(VARHDRSZ + sizeof(int32) + sizeof(float) * dimensions);
    SET_VARSIZE(sum_vec, VARHDRSZ + sizeof(int32) + sizeof(float) * dimensions);

    sum_vec->n = dimensions;
    elog(NOTICE, "num: %d", sum_vec->n);

    for (int32 index = 0; index < dimensions; index++)
        sum_vec->vl_dat[index] = left->vl_dat[index] + right->vl_dat[index];

    PG_RETURN_POINTER(sum_vec);
}

// vector_sub function definition
PG_FUNCTION_INFO_V1(vector_sub);
Datum vector_sub(PG_FUNCTION_ARGS) {
    vector *left = (vector *)PG_GETARG_POINTER(0);
    vector *right = (vector *)PG_GETARG_POINTER(1);
    vector *diff_vec;
    int32 dimensions;

    if (left->n != right->n)
        ereport(ERROR, (errcode(ERRCODE_INVALID_PARAMETER_VALUE)));

    dimensions = left->n;
    diff_vec = (vector *)palloc(VARHDRSZ + sizeof(int32) + sizeof(float) * dimensions);
    SET_VARSIZE(diff_vec, VARHDRSZ + sizeof(int32) + sizeof(float) * dimensions);

    diff_vec->n = dimensions;

    for (int32 index = 0; index < dimensions; index++)
        diff_vec->vl_dat[index] = left->vl_dat[index] - right->vl_dat[index];

    PG_RETURN_POINTER(diff_vec);
}