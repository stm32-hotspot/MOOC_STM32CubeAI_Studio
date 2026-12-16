#!/usr/bin/env python3
import argparse
import csv
import sys
from decimal import Decimal, InvalidOperation


def parse_args():
    parser = argparse.ArgumentParser(
        description="Multiply every numeric CSV value by a configurable factor."
    )
    parser.add_argument("input", help="Path to input CSV file")
    parser.add_argument("output", help="Path to output CSV file")
    parser.add_argument(
        "--factor",
        default="0.00025",  # 1/4000
        help="Multiplication factor to apply to every numeric value (default: 1/4000 = 0.00025)",
    )
    parser.add_argument(
        "--delimiter",
        default=",",
        help="CSV delimiter character (default: ,)",
    )
    parser.add_argument(
        "--encoding",
        default="utf-8",
        help="File encoding (default: utf-8)",
    )
    parser.add_argument(
        "--skip-non-numeric",
        action="store_true",
        help="Leave non-numeric cells unchanged instead of failing",
    )
    return parser.parse_args()


def multiply_cell(value: str, factor: Decimal, skip_non_numeric: bool) -> str:
    stripped = value.strip()
    if stripped == "":
        return value

    try:
        number = Decimal(stripped)
        result = number * factor
        return format(result, "f").rstrip("0").rstrip(".") if "." in format(result, "f") else format(result, "f")
    except InvalidOperation:
        if skip_non_numeric:
            return value
        raise ValueError(f"Non-numeric value encountered: {value!r}")


def process_csv(input_path, output_path, factor, delimiter, encoding, skip_non_numeric):
    with open(input_path, "r", newline="", encoding=encoding) as infile, \
         open(output_path, "w", newline="", encoding=encoding) as outfile:
        reader = csv.reader(infile, delimiter=delimiter)
        writer = csv.writer(outfile, delimiter=delimiter)

        for row_number, row in enumerate(reader, start=1):
            try:
                new_row = [
                    multiply_cell(cell, factor, skip_non_numeric)
                    for cell in row
                ]
                writer.writerow(new_row)
            except ValueError as exc:
                raise ValueError(f"Row {row_number}: {exc}") from exc


def main():
    args = parse_args()

    try:
        factor = Decimal(args.factor)
    except InvalidOperation:
        print(f"Invalid factor: {args.factor!r}", file=sys.stderr)
        sys.exit(2)

    try:
        process_csv(
            input_path=args.input,
            output_path=args.output,
            factor=factor,
            delimiter=args.delimiter,
            encoding=args.encoding,
            skip_non_numeric=args.skip_non_numeric,
        )
    except Exception as exc:
        print(f"Error: {exc}", file=sys.stderr)
        sys.exit(1)

    print(f"Done. Wrote scaled CSV to {args.output}")


if __name__ == "__main__":
    main()
