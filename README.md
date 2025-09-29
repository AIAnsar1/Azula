AZULA — Silent. Fast. Relentless. ⚡
===================================

```
      .o.        oooooooooooo  ooooo     ooo  ooooo               .o.      
     .888.      d'""""""d888'  `888'     `8'  `888'              .888.     
    .8"888.           .888P     888       8    888              .8"888.    
   .8' `888.         d888'      888       8    888             .8' `888.   
  .88ooo8888.      .888P        888       8    888            .88ooo8888.  
 .8'     `888.    d888'    .P   `88.    .8'    888       o   .8'     `888. 
o88o     o8888o .8888888888P      `YbodP'     o888ooooood8  o88o     o8888o

```
> _Reborn in C++23. Minimal noise. Maximum teeth._

AZULA is a no-fluff tool built for **security researchers, red-teamers, and systems engineers** who value speed, control, and surgical precision. Reimplemented in modern **C++23** for concurrency, low overhead and predictable performance. Designed as a modular engine — fast core, composable plugins, clean output.

Why AZULA?
----------

*   **C++23 core** — modern language features, zero-cost abstractions, and deterministic performance.

*   **Blazing concurrency** — efficient thread-pools and async primitives for high throughput.

*   **Modular** — small, focused modules you can swap or extend.

*   **Automatable output** — plain text for humans, JSON for machines.

*   **Lean by design** — minimal logging noise, predictable resource usage.


Features
--------

*   Multi-mode engine (protocol modules, e.g. HTTP, SSH, TCP).

*   Pluggable auth handlers and payload drivers.

*   Rate controls, jitter, and randomized timing to emulate realistic traffic.

*   Output sinks: console, JSON, file.

*   Thread pool + worker queue tuned for high RPS.

*   Extensible config: CLI flags + simple config file.


Quickstart — Build (Linux/macOS)
--------------------------------


```bash
    git clone https://github.com/AIAnsar/Azula.git
    cd Azula
    mkdir -p build && cd build
    cmake -DCMAKE_BUILD_TYPE=Release ..
    cmake --build . --config Release -j$(nproc)
    ./azula --help
```

Usage examples
--------------
```bash
    # Basic scan/attack simulation (example module names)
    ./azula -m http -t 50 -H targets.txt -p "/login" --username admin --passwords rockyou.txt
    
    # Target single host, JSON output
    ./azula -m ssh -H 10.0.0.42 -u root -P passlist.txt --threads 20 --json > results.json
    
    # Profile mode: ramp up threads slowly, add jitter
    ./azula -m tcp -H 192.168.1.100 --port-range 8000-8100 --threads 100 --ramp 60s --jitter
```

> Minimal, clear, and explicit — pick what you need.

Config & Plugins
----------------

AZULA supports:

*   CLI flags (prioritized)

*   Simple YAML config file (azula.yaml)

*   Plugin directory: drop a shared lib to plugins/ and AZULA will discover modules at startup


**Sample config (azula.yaml):**

```yaml
    module: http
    targets:
      - example.com
    threads: 40
    output:
      format: json
      file: /tmp/azula-out.json
    rate_limit: 200/s
```

Output formats
--------------

*   **Human**: concise table + summary.

*   **JSON**: structured events for pipelines and dashboards.

*   **Logfile**: rotating file output.


Example JSON event:
```json
    {
      "timestamp":"2025-09-29T12:00:00Z",
      "target":"10.0.0.1",
      "module":"ssh",
      "status":"success",
      "detail":{"user":"root","password":"s3cr3t"}
    }

```

Extending AZULA
---------------

Want a custom module?

1.  Implement the module interface (IModule) — compile as shared object.

2.  Drop into plugins/ or point --plugin ./my\_mod.so.

3.  AZULA will load it and surface CLI hooks.


API is intentionally tiny: init(), run(target), cleanup() — keep modules focused.

Safety & Legal — READ THIS
--------------------------

**Do not** run AZULA against systems you do **not** own or do **not** have explicit authorization to test. Unauthorized use of security testing tools is illegal and unethical.

Use AZULA only for:

*   your own labs / containers

*   systems where you have written permission

*   accredited penetration testing engagements


The author accepts **no responsibility** for misuse. You are responsible for ensuring lawful use.

Contributing
------------

*   Keep PRs focused and small.

*   Tests are welcome — include unit tests or a reproducible dev scenario.

*   Follow the coding style (clang-format provided).

*   Document new modules and CLI flags.


Roadmap (short)
---------------

*   Harden plugin API and sandboxing.

*   Add more protocol modules (gRPC, WebSocket).

*   Add telemetry adapters (Kafka/HTTP).

*   Prebuilt Docker images for easy lab use.