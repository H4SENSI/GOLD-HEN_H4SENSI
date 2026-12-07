# H4SENSI read-only fan and thermal probe

This payload is intended to run **after GoldHEN is active** on a PS4. It performs a read-only preflight:

- Opens `/dev/icc_fan` with `O_RDONLY` to check whether the fan-control device node is present and accessible.
- Calls `sceKernelGetCpuTemperature` three times and checks that the returned CPU/APU temperatures are plausible and repeatable.
- Reads `/data/fan_control/fan_control.ini`, if present, to report the optional threshold configured by the third-party Fan Control payload.
- Does not issue fan-control IOCTLs, write configuration files, change thresholds, alter fan duty, or disable thermal protections.

## Build

The repository workflow `Build fan-health diagnostic` downloads the public `ps4-payload-dev/sdk` release, compiles the ELF and publishes it as a GitHub Actions artifact named `h4sensi-fan-health`.

The SDK README lists firmware 13.52 among its working-firmware targets, but the SDK's own README still marks it unconfirmed. Compilation is therefore not proof of runtime compatibility. Do not treat this payload as hardware-validated until it has been run successfully on the specific PS4 model and 13.52 console.

## Interpreting the result

A successful CPU/APU reading proves that the API returned plausible values; it does not certify sensor calibration. Opening `/dev/icc_fan` proves device access only; it does not measure RPM or prove the physical fan turns correctly. A mechanical fan inspection is still required for vibration, scraping, or bearing noise.

This payload is diagnostic only. It is not a fan controller.
