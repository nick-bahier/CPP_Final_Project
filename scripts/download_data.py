import yfinance as yf
import pandas as pd
import os

os.makedirs("data/historical", exist_ok=True)

symbols = ["AAPL", "MSFT", "GOOGL"]

for symbol in symbols:
    print(f"Downloading {symbol}...")
    df = yf.download(symbol, start="2020-01-01", end="2024-01-01")
    df = df[["Open", "High", "Low", "Close", "Volume"]]
    df.columns = ["open", "high", "low", "close", "volume"]
    df.index.name = "date"
    df.to_csv(f"data/historical/{symbol}.csv")
    print(f"Saved {symbol}.csv — {len(df)} bars")

print("Done.")