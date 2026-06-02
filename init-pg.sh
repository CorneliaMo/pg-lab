#!/bin/bash
initdb -D "$PGDATA"
echo "listen_addresses = '*'" >> "$PGDATA/postgresql.conf"
echo "port = 55432" >> "$PGDATA/postgresql.conf"
pg_ctl -D "$PGDATA" -l "$HOME/pg-lab/postgres.log" start
createdb -p 55432 lab
