#!/usr/bin/env python3
import sqlite3
import unicodedata
import os

db_dir = os.path.expanduser("~/.local/share/tuxiqoda")
db_path = os.path.join(db_dir, "unicode.db")

os.makedirs(db_dir, exist_ok=True)

print(f"Generating Unicode database at {db_path}...")
conn = sqlite3.connect(db_path)
c = conn.cursor()

c.execute("DROP TABLE IF EXISTS chars")
c.execute("""
    CREATE VIRTUAL TABLE chars
    USING fts5(name, codepoint UNINDEXED, tokenize='unicode61')
""")

batch = []
count = 0
for cp in range(0x110000):
    try:
        name = unicodedata.name(chr(cp))
        batch.append((name, cp))
        count += 1
        if len(batch) >= 1000:
            c.executemany("INSERT INTO chars VALUES (?, ?)", batch)
            batch = []
    except ValueError:
        pass

if batch:
    c.executemany("INSERT INTO chars VALUES (?, ?)", batch)

conn.commit()
conn.close()
print(f"Done. {count} characters indexed.")
