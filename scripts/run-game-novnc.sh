#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
NOVNC_DIR="$ROOT_DIR/vendor/noVNC"
NOVNC_PROXY="$NOVNC_DIR/utils/novnc_proxy"
DISPLAY="${GAME_DISPLAY:-:99}"
GAME_RESOLUTION="${GAME_RESOLUTION:-1366x786}"
VNC_PORT="${VNC_PORT:-5900}"
NOVNC_PORT="${NOVNC_PORT:-6080}"
NOVNC_HOST="127.0.0.1"

if [[ ! "$GAME_RESOLUTION" =~ ^([0-9]{3,4})x([0-9]{3,4})$ ]]; then
	printf 'GAME_RESOLUTION must be WIDTHxHEIGHT (for example, 1366x786): %s\n' \
		"$GAME_RESOLUTION" >&2
	exit 1
fi
GAME_WIDTH="${BASH_REMATCH[1]}"
GAME_HEIGHT="${BASH_REMATCH[2]}"
if (( 10#$GAME_WIDTH < 640 || 10#$GAME_WIDTH > 7680 ||
      10#$GAME_HEIGHT < 480 || 10#$GAME_HEIGHT > 4320 )); then
	printf 'GAME_RESOLUTION is outside the supported range: %s\n' \
		"$GAME_RESOLUTION" >&2
	exit 1
fi

if [[ ! -x "$NOVNC_PROXY" ]]; then
	echo "The noVNC repository is missing at $NOVNC_DIR." >&2
	exit 1
fi

missing_commands=()
for command in Xvfb x11vnc vncpasswd glxinfo ss python3; do
	if ! command -v "$command" >/dev/null 2>&1; then
		missing_commands+=("$command")
	fi
done
if ((${#missing_commands[@]})); then
	printf 'Required commands are missing: %s\n' "${missing_commands[*]}" >&2
	echo 'Install them on Debian/Ubuntu with: sudo apt-get update && sudo apt-get install xvfb x11vnc tigervnc-tools mesa-utils iproute2 python3' >&2
	exit 1
fi

for port in "$VNC_PORT" "$NOVNC_PORT"; do
	if [[ ! "$port" =~ ^[0-9]{1,5}$ ]] || (( 10#$port < 1024 || 10#$port > 65535 )); then
		printf 'Invalid port: %s (expected 1024-65535)\n' "$port" >&2
		exit 1
	fi
	if ss -H -ltn "( sport = :$port )" | grep -q .; then
		printf 'Port %s is already in use; stop that service before starting the game.\n' \
			"$port" >&2
		exit 1
	fi
done

if [[ ! "$DISPLAY" =~ ^:[0-9]+$ ]]; then
	printf 'GAME_DISPLAY must use the form :N (for example, :99): %s\n' "$DISPLAY" >&2
	exit 1
fi
DISPLAY_NUMBER="${DISPLAY#:}"
if [[ -e "/tmp/.X11-unix/X$DISPLAY_NUMBER" || -e "/tmp/.X$DISPLAY_NUMBER-lock" ]]; then
	printf 'X display %s is already in use.\n' "$DISPLAY" >&2
	exit 1
fi
if [[ ! -x "$ROOT_DIR/bin/Game" ]]; then
	echo "Build the game first with: make" >&2
	exit 1
fi
VNC_PASSWORD="${VNC_PASSWORD:-$(python3 -c 'import secrets, string; print("".join(secrets.choice(string.ascii_letters + string.digits) for _ in range(8)))')}"
if [[ ${#VNC_PASSWORD} -ne 8 ]]; then
	echo "Set VNC_PASSWORD to exactly 8 characters (the VNC protocol limit)." >&2
	exit 1
fi

RUNTIME_DIR="$(mktemp -d "${TMPDIR:-/tmp}/engine-novnc.XXXXXX")"
chmod 700 "$RUNTIME_DIR"
PIDS=()

cleanup() {
	local exit_status=$?
	for pid in "${PIDS[@]}"; do
		kill "$pid" 2>/dev/null || true
	done
	for pid in "${PIDS[@]}"; do
		wait "$pid" 2>/dev/null || true
	done
	if [[ $exit_status -eq 0 ]]; then
		rm -rf -- "$RUNTIME_DIR"
	else
		printf 'Startup logs retained at: %s\n' "$RUNTIME_DIR" >&2
	fi
}
trap cleanup EXIT INT TERM

printf '%s\n' "$VNC_PASSWORD" | vncpasswd -f >"$RUNTIME_DIR/vnc.pass"
chmod 600 "$RUNTIME_DIR/vnc.pass"
Xvfb "$DISPLAY" -screen 0 "${GAME_RESOLUTION}x24" +extension GLX +render -noreset \
	>"$RUNTIME_DIR/xvfb.log" 2>&1 &
PIDS+=("$!")

ready=false
for _ in {1..40}; do
	if DISPLAY="$DISPLAY" glxinfo -B >/dev/null 2>&1; then
		ready=true
		break
	fi
	sleep 0.25
done
if [[ "$ready" != true ]]; then
	echo "Xvfb did not become ready; see $RUNTIME_DIR/xvfb.log" >&2
	exit 1
fi

x11vnc -display "$DISPLAY" -rfbauth "$RUNTIME_DIR/vnc.pass" \
	-rfbport "$VNC_PORT" -localhost -forever -noxdamage -repeat \
	>"$RUNTIME_DIR/x11vnc.log" 2>&1 &
PIDS+=("$!")

"$NOVNC_PROXY" \
	--listen "$NOVNC_HOST:$NOVNC_PORT" --vnc "127.0.0.1:$VNC_PORT" \
	--web "$NOVNC_DIR" \
	>"$RUNTIME_DIR/novnc.log" 2>&1 &
PIDS+=("$!")

sleep 1
for pid in "${PIDS[@]}"; do
	if ! kill -0 "$pid" 2>/dev/null; then
		echo "A display/VNC process failed to start; check the retained logs." >&2
		exit 1
	fi
done

printf 'Forward port %s as Private in VS Code, then open /vnc.html\n' \
	"$NOVNC_PORT"
printf 'Fullscreen %s\n' \
	"$GAME_RESOLUTION"
printf 'VNC password: %s\n' "$VNC_PASSWORD"
unset VNC_PASSWORD

cd "$ROOT_DIR"
DISPLAY="$DISPLAY" LIBGL_ALWAYS_SOFTWARE=1 \
	"$ROOT_DIR/bin/Game"