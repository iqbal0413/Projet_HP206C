import sqlite3
from datetime import datetime

class Database:
    def __init__(self, db_file="hp206c_data.db"):
        self.conn = sqlite3.connect(db_file, check_same_thread=False)
        self.create_table()

    def create_table(self):
        self.conn.execute("""
            CREATE TABLE IF NOT EXISTS mesures (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                timestamp TEXT,
                pression REAL,
                temperature REAL,
                altitude REAL
            )
        """)
        self.conn.commit()

    def insert(self, pression, temperature, altitude):
        ts = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        self.conn.execute(
            "INSERT INTO mesures (timestamp,pression,temperature,altitude) VALUES (?,?,?,?)",
            (ts, pression, temperature, altitude)
        )
        self.conn.commit()

    def get_history(self, limit=100):
        cur = self.conn.execute(
            "SELECT timestamp,pression,temperature,altitude FROM mesures ORDER BY id DESC LIMIT ?",
            (limit,)
        )
        return cur.fetchall()

    def close(self):
        self.conn.close()