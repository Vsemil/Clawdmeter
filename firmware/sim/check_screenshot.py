"""Compare the shared USB/BLE screenshot with the simulated panel in virtual time."""

import os
import socket
import subprocess
import sys
import tempfile


def check(stream, log):
    def request(command):
        stream.write((command + "\n").encode())
        stream.flush()
        fields = stream.readline().split()
        if not fields or fields[0] != (b"frame" if command == "frame" else b"ok"):
            raise RuntimeError(f"{command} failed: {fields!r}")
        return fields

    def capture(name, delay, ack=None):
        start = os.fstat(log.fileno()).st_size
        request(f"advance {delay}")
        request("cmd screenshot")
        request("advance 1")
        _, width, height, _, _, size = request("frame")
        panel = stream.read(int(size))
        data = os.pread(log.fileno(), os.fstat(log.fileno()).st_size - start, start)
        marker = b"SCREENSHOT_START %s %s %s\n" % (width, height, size)
        messages, found, pixels = data.partition(marker)
        if ack and ack not in messages:
            raise AssertionError(f"{name}: missing device response {ack!r}")
        if not found or len(panel) != int(size) or pixels[:int(size)] != panel:
            raise AssertionError(f"{name}: screenshot missing or different from display")

    request("link 1")
    request('payload {"ok":true,"pv":"codex","s":42,"sr":109,"w":17,"wr":2501,'
            '"st":"allowed","tf":24,"ds":3}')
    capture("meters", 1400)
    request("cmd clawd screensaver")
    # Repeated redraws followed by a new overlay stress LVGL's fixed-size heap.
    capture("start screensaver", 200, b'{"clawd":"screensaver","ok":true}')
    for i in range(9):
        capture(f"intro {i}", 200)
    capture("face", 2000)
    capture("blink", 200)
    capture("screensaver", 500)
    request("cmd ota_ui 50")
    capture("update", 400, b'{"ota_ui":true}')
    request("cmd ota_ui off")
    capture("after update", 350, b'{"ota_ui":false}')
    request("cmd clawd home")
    capture("back to meters", 3400, b'{"clawd":"home","ok":true}')
    request("quit")


def main(program):
    client, server = socket.socketpair()
    with client, server, tempfile.TemporaryFile() as log:
        client.settimeout(8)
        env = dict(os.environ, SIM_CTRL_FD=str(server.fileno()),
                   SDL_VIDEODRIVER="dummy", SIM_LANG="ru")
        with subprocess.Popen([program], stdout=log, env=env,
                              pass_fds=(server.fileno(),)) as sim:
            server.close()
            try:
                with client.makefile("rwb") as stream:
                    check(stream, log)
                if sim.wait(timeout=5):
                    raise RuntimeError(f"simulator exited with {sim.returncode}")
            finally:
                if sim.poll() is None:
                    sim.kill()
    print("All screenshots match the simulated display")


if __name__ == "__main__":
    main(sys.argv[1])
