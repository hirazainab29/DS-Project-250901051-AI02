"""One command: data -> compile -> benchmark -> graphs -> report."""
import os, subprocess, sys

exe = "triage.exe" if os.name == "nt" else "./triage"
def run(*cmd):
    print(">", " ".join(cmd), flush=True)
    subprocess.run(cmd, check=True)

run(sys.executable, "data_scripts/generate_data.py")
run("g++", "-std=c++17", "-O2", "-Wall", "src/main.cpp", "-o", "triage")
run(exe, "--bench")
run(sys.executable, "benchmarks/plot.py")
run(sys.executable, "report/make_report.py")
