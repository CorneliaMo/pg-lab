#!/bin/bash
make -j$(nproc)
pg_ctl -D "$PGDATA" stop -m fast
make install
pg_ctl -D "$PGDATA" -l "$HOME/pg-lab/postgres.log" start
