/*
 * H4SENSI PS4 Fan / Thermal Sensor Probe
 *
 * Read-only diagnostic for use AFTER GoldHEN has been activated.
 * Tested for compilation by the repository CI; hardware readings must still
 * be collected on the target console and firmware.
 *
 * This program does NOT:
 *   - issue fan-control IOCTLs
 *   - write to /dev/icc_fan
 *   - change a fan threshold or PWM/duty value
 *   - create or edit configuration files
 */

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define FAN_DEVICE "/dev/icc_fan"
#define FAN_CONFIG "/data/fan_control/fan_control.ini"
#define SENSOR_SAMPLES 3
#define SENSOR_SAMPLE_DELAY_SECONDS 1
#define TEMP_MIN_C 0
#define TEMP_MAX_C 120
#define FAN_CONFIG_MIN_C 60
#define FAN_CONFIG_MAX_C 80

/* Exported by libkernel on supported PS4 firmware. */
extern int sceKernelGetCpuTemperature(int *out_celsius);

static void line(const char *text)
{
    puts(text);
    fflush(stdout);
}

static int probe_fan_device(void)
{
    int fd = open(FAN_DEVICE, O_RDONLY, 0);
    if (fd < 0) {
        printf("[FAN DEVICE] ERROR: open(%s, read-only) failed: errno=%d (%s)\n",
               FAN_DEVICE, errno, strerror(errno));
        return 0;
    }

    close(fd);
    printf("[FAN DEVICE] OK: %s is present and opens read-only.\n", FAN_DEVICE);
    return 1;
}

/*
 * Check the optional configuration created by the third-party
 * grimstatic/payload-fan-control-ps4 project. This is informational only:
 * absence means that this particular config is not installed.
 */
static void inspect_optional_fan_config(void)
{
    FILE *file = fopen(FAN_CONFIG, "r");
    if (!file) {
        if (errno == ENOENT) {
            printf("[FAN CONFIG] NOT FOUND: %s (no config from that payload).\n",
                   FAN_CONFIG);
        } else {
            printf("[FAN CONFIG] UNREADABLE: %s: errno=%d (%s)\n",
                   FAN_CONFIG, errno, strerror(errno));
        }
        return;
    }

    char buffer[256];
    int found = 0;
    int valid = 0;
    long threshold = -1;

    while (fgets(buffer, sizeof(buffer), file)) {
        char *cursor = buffer;
        while (*cursor == ' ' || *cursor == '\t') cursor++;
        if (strncmp(cursor, "threshold=", 10) != 0) continue;

        found++;
        errno = 0;
        char *end = NULL;
        long value = strtol(cursor + 10, &end, 10);
        if (end == cursor + 10 || errno == ERANGE || value < LONG_MIN || value > LONG_MAX) {
            continue;
        }

        while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') end++;
        if (*end != '\0' && *end != '#' && *end != ';') continue;

        threshold = value;
        valid = (threshold >= FAN_CONFIG_MIN_C && threshold <= FAN_CONFIG_MAX_C);
        break;
    }

    int read_error = ferror(file);
    fclose(file);

    if (read_error) {
        line("[FAN CONFIG] ERROR: read failure while inspecting the optional config.");
    } else if (found == 0) {
        line("[FAN CONFIG] WARNING: file exists but has no threshold= entry.");
    } else if (!valid) {
        printf("[FAN CONFIG] WARNING: threshold=%ld is outside the documented %d-%d C range. Nothing was changed.\n",
               threshold, FAN_CONFIG_MIN_C, FAN_CONFIG_MAX_C);
    } else {
        printf("[FAN CONFIG] INFO: threshold=%ld C found. It was read only; no value was changed.\n",
               threshold);
    }
}

static int probe_temperature_sensor(void)
{
    int valid_samples = 0;
    int minimum = INT_MAX;
    int maximum = INT_MIN;

    printf("[THERMAL SENSOR] Reading CPU/APU temperature %d times...\n",
           SENSOR_SAMPLES);

    for (int sample = 0; sample < SENSOR_SAMPLES; sample++) {
        int celsius = -1;
        int result = sceKernelGetCpuTemperature(&celsius);

        if (result != 0) {
            printf("[THERMAL SENSOR] SAMPLE %d ERROR: sceKernelGetCpuTemperature returned %d.\n",
                   sample + 1, result);
        } else if (celsius < TEMP_MIN_C || celsius > TEMP_MAX_C) {
            printf("[THERMAL SENSOR] SAMPLE %d INVALID: %d C is outside the sanity range.\n",
                   sample + 1, celsius);
        } else {
            printf("[THERMAL SENSOR] SAMPLE %d OK: %d C\n", sample + 1, celsius);
            if (celsius < minimum) minimum = celsius;
            if (celsius > maximum) maximum = celsius;
            valid_samples++;
        }

        fflush(stdout);
        if (sample + 1 < SENSOR_SAMPLES) sleep(SENSOR_SAMPLE_DELAY_SECONDS);
    }

    if (valid_samples == 0) {
        line("[THERMAL SENSOR] FAIL: no valid readings. Treat the sensor as unverified.");
        return 0;
    }

    printf("[THERMAL SENSOR] SUMMARY: %d/%d valid sample(s), range %d-%d C.\n",
           valid_samples, SENSOR_SAMPLES, minimum, maximum);

    if (valid_samples != SENSOR_SAMPLES) {
        line("[THERMAL SENSOR] WARNING: intermittent readings; do not assume the sensor is healthy.");
        return 0;
    }

    if (maximum >= 85) {
        line("[THERMAL SENSOR] WARNING: temperature is high (85 C or more). Stop the test and let the console cool; do not lower fan protection.");
        return 0;
    }

    line("[THERMAL SENSOR] OK: the CPU/APU temperature API returned repeated plausible readings.");
    return 1;
}

int main(void)
{
    line("==============================================");
    line("H4SENSI // READ-ONLY FAN & THERMAL DIAGNOSTIC");
    line("Firmware target: PS4 13.52");
    line("Mode: READ ONLY — NO FAN SETTINGS WILL BE CHANGED");
    line("Run this payload only after GoldHEN is active.");
    line("==============================================");

    int fan_device_ok = probe_fan_device();
    inspect_optional_fan_config();
    int sensor_ok = probe_temperature_sensor();

    line("----------------------------------------------");
    printf("[FINAL] FAN_DEVICE=%s THERMAL_SENSOR=%s\n",
           fan_device_ok ? "OK" : "FAIL",
           sensor_ok ? "OK" : "FAIL");
    if (fan_device_ok && sensor_ok) {
        line("[FINAL] BASIC READ-ONLY CHECKS PASSED. This does not prove the physical fan spins correctly or certify sensor calibration.");
    } else {
        line("[FINAL] CHECK FAILED OR UNVERIFIED. Do not change fan thresholds; inspect cooling hardware and obtain a temperature reading from a trusted diagnostic.");
    }
    line("[FINAL] No files, thresholds, fan duty, or thermal protections were modified.");
    fflush(stdout);

    return (fan_device_ok && sensor_ok) ? 0 : 2;
}
