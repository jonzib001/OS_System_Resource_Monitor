"""Linux terminal tests only. The C monitor has no Python dependency."""
import errno
import os
import pty
import re
import select
import signal
import subprocess
import tempfile
import termios
import time
from pathlib import Path

EXE = str(Path("./resource_monitor").resolve())
ENV = dict(os.environ, TERM="xterm-256color", LC_ALL="C")
ENV.pop("NO_COLOR", None)


def run(*args, success=True, **kwargs):
    result = subprocess.run([EXE, *args], timeout=12, env=ENV,
                            stderr=subprocess.PIPE, **kwargs)
    assert (result.returncode == 0) == success, (args, result.returncode, result.stderr)
    if not success:
        assert result.stderr
        print("Rejected", *args, "exit", result.returncode)
    return result


def check_frames(data, count, order):
    assert b"\x1b" not in data
    frames = data.decode().split("SYSTEM RESOURCE MONITOR")[1:]
    assert len(frames) == count
    for i, frame in enumerate(frames, 1):
        assert f"Sample {i}/{count}" in frame
        assert f"BY {order}" in frame and "Visible PIDs:" in frame
        assert "ALERTS" in frame and "Log:" in frame
        assert len(re.findall(r"\[[#-]{20}\]", frame)) >= 3
        rows = re.findall(r"^ +\d+  .{20}   \S +(\S+) +(\S+) +\S+$", frame, re.M)
        assert rows
        values = [row[0 if order == "CPU" else 1] for row in rows]
        numbers = [float(x) if x != "N/A" else -1 for x in values]
        assert numbers == sorted(numbers, reverse=True)


def cli_checks():
    assert b"--sort" in run("--help", stdout=subprocess.PIPE).stdout
    for args in [("--config", "/path/that/does/not/exist"), ("--interval", "0"),
                 ("--samples", "-1"), ("--sort", "disk"), ("--unknown",),
                 ("--samples",), ("--plain", "--plain")]:
        run(*args, success=False, stdout=subprocess.PIPE)
    for args, count, interval, order in [
        ([], 3, 1, "CPU"), (["--sort", "memory"], 3, 1, "MEMORY"),
        (["--interval", "2"], 2, 2, "CPU")
    ]:
        start = time.monotonic()
        data = run(*args, "--samples", str(count), "--plain", stdout=subprocess.PIPE).stdout
        elapsed = time.monotonic() - start
        check_frames(data, count, order)
        assert elapsed >= count * interval and f"Refresh: {interval}s".encode() in data
        print(f"PASS {order}: {count} updates at {interval}s in {elapsed:.2f}s")
    with tempfile.TemporaryFile() as out:
        run("--samples", "2", "--plain", stdout=out)
        out.seek(0)
        check_frames(out.read(), 2, "CPU")
    data = run("--sort", "cpu", "--samples", "1", stdout=subprocess.PIPE).stdout
    check_frames(data, 1, "CPU")
    print("PASS redirected file and automatic pipe fallback")


def terminal(args, until, *, term="xterm-256color", stop=None, delay=0):
    # forkpty makes Ctrl+C a terminal-generated SIGINT for the child alone.
    pid, fd = pty.fork()
    if pid == 0:
        os.execve(EXE, [EXE, *args], dict(ENV, TERM=term))
    data = b""
    deadline = time.monotonic() + 10
    started = time.monotonic()
    sent = None
    status = None
    try:
        before = termios.tcgetattr(fd)
        while time.monotonic() < deadline:
            if select.select([fd], [], [], 0.1)[0]:
                try:
                    chunk = os.read(fd, 8192)
                except OSError as error:
                    if error.errno != errno.EIO:  # Linux PTY end of file
                        raise
                    break
                if not chunk:
                    break
                data += chunk
            if stop and sent is None and until in data:
                time.sleep(delay)
                sent = time.monotonic()
                if stop == signal.SIGINT:
                    os.write(fd, b"\x03")
                else:
                    os.kill(pid, stop)
        else:
            raise TimeoutError(args)
        _, status, usage = os.wait4(pid, 0)
        code = os.waitstatus_to_exitcode(status)
        assert code == 0 and until in data, (args, code, sent, data[-180:])
        assert termios.tcgetattr(fd) == before
        if stop:
            assert sent and b"Monitor stopped." in data
            latency = time.monotonic() - sent
            assert latency < 1
            cpu = usage.ru_utime + usage.ru_stime
            wall = time.monotonic() - started
            print(f"PASS {stop.name}: exit {latency*1000:.1f} ms, CPU {cpu:.4f}s / {wall:.2f}s")
            if stop == signal.SIGINT and wall >= 1:
                assert cpu < wall / 2
        return data
    finally:
        if status is None:
            os.kill(pid, signal.SIGKILL)
            os.waitpid(pid, 0)
        os.close(fd)


def terminal_checks():
    live = terminal([], b"Sample 3", stop=signal.SIGINT)
    # Interrupt both a frame in progress and a long idle wait.
    for _ in range(3):
        terminal(["--sort", "memory"], b"Sample 1", stop=signal.SIGINT)
    terminal(["--interval", "60"], b"Warming up", stop=signal.SIGINT, delay=0.2)
    assert live.count(b"\x1b[2J") >= 3 and b"\x1b[1;36m" in live
    assert live.count(b"\x1b[1;") == live.count(b"\x1b[0m")
    assert b"Ctrl+C to exit" in live and b"Warming up" in live
    terminal(["--interval", "60"], b"Warming up", stop=signal.SIGTERM, delay=0.2)
    mono = terminal(["--no-color", "--samples", "1"], b"Sample 1/1")
    assert b"\x1b[2J" in mono and not re.search(rb"\x1b\[[0-9;]*m", mono)
    for args, term in [(["--plain"], "xterm"), ([], "dumb")]:
        text = terminal([*args, "--samples", "1"], b"Sample 1/1", term=term)
        assert b"\x1b" not in text
    print("PASS PTY refresh, color reset, terminal settings, no-color, plain and dumb")


def alert_checks():
    Path("demo.conf").write_text("ram_warning=0.01\npersistence_samples=1\n"
                                 "log_path=.\nfilesystem_path=/dev/null/missing\ntop_count=1\n")
    data = terminal(["--config", "demo.conf", "--samples", "2"], b"Sample 2/2")
    assert data.count(b"LOG ERROR") == 2 and data.count(b"Log error for RAM") == 1
    assert b"NORMAL -> WARNING" in data and b"\x1b[1;33m" in data
    assert data.count(b"Top:") == 2 and b"TOP 1 BY CPU" in data
    assert b"DISK  N/A" in data and b"Saved: 0" in data
    print("PASS visible warning, independent RAM leader, sticky log failure and unavailable disk")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as work:
        os.chdir(work)
        Path("logs").mkdir()
        cli_checks()
        terminal_checks()
        alert_checks()
        os.chdir("/")
