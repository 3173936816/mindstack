#!/usr/bin/env python3
"""Simple asyncio HTTP stress tool for the mindstack test server.

Example:
    python3 scripts/http_stress.py http://127.0.0.1:5000/healthz -c 50 -n 5000
    python3 scripts/http_stress.py http://127.0.0.1:5000/ -c 20 -d 10
"""

import argparse
import asyncio
import ssl
import sys
import time
from collections import Counter
from urllib.parse import urlsplit


class Stats:
    def __init__(self):
        self.issued = 0
        self.completed = 0
        self.failed = 0
        self.bytes = 0
        self.latencies = []
        self.statuses = Counter()
        self.errors = Counter()
        self.deadline = None


async def read_response(reader):
    head = await reader.readuntil(b"\r\n\r\n")
    lines = head.decode("latin1").split("\r\n")
    parts = lines[0].split()
    if len(parts) < 2:
        raise RuntimeError("bad status line: %r" % (lines[0],))

    status = int(parts[1])
    headers = {}
    for line in lines[1:]:
        if ":" in line:
            key, value = line.split(":", 1)
            headers[key.strip().lower()] = value.strip()

    if headers.get("transfer-encoding", "").lower() == "chunked":
        body = bytearray()
        while True:
            size_line = await reader.readline()
            if not size_line:
                raise RuntimeError("unexpected eof in chunked body")
            size = int(size_line.strip().split(b";", 1)[0], 16)
            if size == 0:
                while True:
                    trailer = await reader.readline()
                    if trailer in (b"\r\n", b"\n", b""):
                        break
                break
            body += await reader.readexactly(size)
            await reader.readexactly(2)
        return status, headers, bytes(body)

    length = int(headers.get("content-length", "0"))
    body = await reader.readexactly(length) if length else b""
    return status, headers, body


async def worker(args, stats, start_event):
    request = (
        "GET %s HTTP/1.1\r\n"
        "Host: %s:%d\r\n"
        "User-Agent: mindstack-stress\r\n"
        "Accept: */*\r\n"
        "Connection: %s\r\n"
        "\r\n"
    )
    connection_header = "keep-alive" if args.keepalive else "close"
    request = (request % (args.path, args.host, args.port, connection_header)).encode("latin1")

    reader = None
    writer = None

    try:
        while True:
            if stats.deadline is not None and time.monotonic() >= stats.deadline:
                break
            if args.requests is not None:
                if stats.issued >= args.requests:
                    break
                stats.issued += 1

            started = time.perf_counter()
            try:
                if writer is None or not args.keepalive:
                    reader, writer = await asyncio.wait_for(
                        asyncio.open_connection(args.host, args.port, ssl=args.ssl),
                        timeout=args.timeout,
                    )

                writer.write(request)
                await asyncio.wait_for(writer.drain(), timeout=args.timeout)
                status, headers, body = await asyncio.wait_for(
                    read_response(reader), timeout=args.timeout
                )

                stats.latencies.append(time.perf_counter() - started)
                stats.statuses[status] += 1
                stats.bytes += len(body)
                stats.completed += 1

                if headers.get("connection", "").lower() == "close":
                    writer.close()
                    await writer.wait_closed()
                    reader = None
                    writer = None

                if not args.keepalive:
                    writer.close()
                    await writer.wait_closed()
                    reader = None
                    writer = None
            except Exception as exc:
                stats.failed += 1
                name = type(exc).__name__ + ": " + str(exc)
                stats.errors[name[:120]] += 1
                if writer is not None:
                    try:
                        writer.close()
                        await writer.wait_closed()
                    except Exception:
                        pass
                reader = None
                writer = None
    finally:
        if writer is not None:
            writer.close()
            try:
                await writer.wait_closed()
            except Exception:
                pass


def percentile(sorted_values, pct):
    if not sorted_values:
        return 0.0
    if len(sorted_values) == 1:
        return sorted_values[0]
    pos = (len(sorted_values) - 1) * pct / 100.0
    lower = int(pos)
    upper = min(lower + 1, len(sorted_values) - 1)
    fraction = pos - lower
    return sorted_values[lower] * (1 - fraction) + sorted_values[upper] * fraction


def parse_args():
    parser = argparse.ArgumentParser(description="HTTP stress test tool")
    parser.add_argument("url", help="target URL, e.g. http://127.0.0.1:5000/healthz")
    parser.add_argument("-c", "--concurrency", type=int, default=10)
    parser.add_argument("-n", "--requests", type=int, default=None,
                        help="total number of requests (default 1000 if no duration)")
    parser.add_argument("-d", "--duration", type=float, default=None,
                        help="test duration in seconds")
    parser.add_argument("-t", "--timeout", type=float, default=5.0,
                        help="per-request timeout in seconds")
    parser.add_argument("--no-keepalive", dest="keepalive", action="store_false")
    parser.add_argument("--insecure", dest="ssl_verify", action="store_false",
                        help="disable TLS certificate verification")
    parser.set_defaults(keepalive=True, ssl_verify=False)
    return parser.parse_args()


async def run(args):
    parts = urlsplit(args.url)
    if parts.scheme not in ("http", "https"):
        raise ValueError("url scheme must be http or https")
    if not parts.hostname:
        raise ValueError("url has no host")

    ssl_context = None
    if parts.scheme == "https":
        ssl_context = ssl.create_default_context()
        if not args.ssl_verify:
            ssl_context.check_hostname = False
            ssl_context.verify_mode = ssl.CERT_NONE

    args.host = parts.hostname
    args.port = parts.port or (443 if parts.scheme == "https" else 80)
    args.path = parts.path or "/"
    if parts.query:
        args.path += "?" + parts.query
    args.ssl = ssl_context

    if args.requests is None and args.duration is None:
        args.requests = 1000

    stats = Stats()
    if args.duration is not None:
        stats.deadline = time.monotonic() + args.duration

    started = time.perf_counter()
    tasks = [asyncio.create_task(worker(args, stats, None))
             for _ in range(max(1, args.concurrency))]
    await asyncio.gather(*tasks)
    elapsed = time.perf_counter() - started

    latencies = sorted(stats.latencies)
    total = stats.completed + stats.failed
    rps = total / elapsed if elapsed > 0 else 0.0

    print("target      : %s" % args.url)
    print("concurrency : %d" % args.concurrency)
    print("elapsed     : %.3f s" % elapsed)
    print("total       : %d (ok=%d, failed=%d)" %
          (total, stats.completed, stats.failed))
    print("throughput  : %.1f req/s" % rps)
    if stats.statuses:
        print("statuses    : " +
              ", ".join("%s=%s" % (k, v) for k, v in sorted(stats.statuses.items())))
    if latencies:
        print("latency ms  : avg=%.2f p50=%.2f p90=%.2f p99=%.2f max=%.2f" % (
            sum(latencies) / len(latencies) * 1000,
            percentile(latencies, 50) * 1000,
            percentile(latencies, 90) * 1000,
            percentile(latencies, 99) * 1000,
            latencies[-1] * 1000,
        ))
    print("body bytes  : %d" % stats.bytes)
    if stats.errors:
        print("errors:")
        for message, count in stats.errors.most_common(10):
            print("  %d x %s" % (count, message))

    return 0 if stats.failed == 0 and stats.completed > 0 else 1


def main():
    args = parse_args()
    try:
        return asyncio.run(run(args))
    except KeyboardInterrupt:
        return 130
    except Exception as exc:
        print("stress test failed: %s" % exc, file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
