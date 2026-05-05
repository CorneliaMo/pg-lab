-- 清理旧表
DROP TABLE IF EXISTS hj_outer_orders;
DROP TABLE IF EXISTS hj_inner_products;

-- INNER 表：商品表
CREATE TABLE hj_inner_products (
    product_id      INTEGER PRIMARY KEY,
    sku             TEXT,
    category_id     INTEGER,
    price_cents     INTEGER,
    stock_qty       INTEGER,
    product_name    TEXT
);

-- OUTER 表：订单表
CREATE TABLE hj_outer_orders (
    order_id        INTEGER PRIMARY KEY,
    product_id      INTEGER,
    customer_id     INTEGER,
    quantity        INTEGER,
    order_amount    INTEGER,
    order_note      TEXT
);

-- 插入 1000 行 INNER 数据
-- product_id 随机生成，并保证唯一，范围是 100000 ~ 999999
WITH random_product_ids AS (
    SELECT id AS product_id
    FROM generate_series(100000, 999999) AS g(id)
    ORDER BY random()
    LIMIT 1000
)
INSERT INTO hj_inner_products (
    product_id,
    sku,
    category_id,
    price_cents,
    stock_qty,
    product_name
)
SELECT
    product_id,
    'SKU-' || substr(md5(random()::text), 1, 10),
    floor(random() * 20 + 1)::integer,
    floor(random() * 99900 + 100)::integer,
    floor(random() * 500)::integer,
    'Product-' || substr(md5(random()::text), 1, 8)
FROM random_product_ids;

-- 插入 1000 行 OUTER 数据
-- 其中 800 行可以匹配 INNER
-- 其中 200 行故意无法匹配 INNER
WITH inner_keys AS (
    SELECT array_agg(product_id) AS product_ids
    FROM hj_inner_products
)
INSERT INTO hj_outer_orders (
    order_id,
    product_id,
    customer_id,
    quantity,
    order_amount,
    order_note
)
SELECT
    gs AS order_id,

    CASE
        -- 前 800 行：product_id 从 INNER 表中随机选择，可以匹配
        WHEN gs <= 800 THEN
            product_ids[floor(random() * array_length(product_ids, 1) + 1)::integer]

        -- 后 200 行：product_id 使用 INNER 不会出现的范围，故意无法匹配
        ELSE
            2000000 + gs
    END AS product_id,

    floor(random() * 10000 + 1)::integer AS customer_id,
    floor(random() * 10 + 1)::integer AS quantity,
    floor(random() * 200000 + 100)::integer AS order_amount,

    CASE
        WHEN gs <= 800 THEN
            'Matched-Order-' || substr(md5(random()::text), 1, 8)
        ELSE
            'Unmatched-Order-' || substr(md5(random()::text), 1, 8)
    END AS order_note
FROM generate_series(1, 1000) AS gs
CROSS JOIN inner_keys;