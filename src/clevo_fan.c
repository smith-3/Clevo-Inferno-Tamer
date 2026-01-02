/*
 * clevo_fan.c - Clevo EC Fan Control Utility
 * 
 * Usage:
 *   sudo ./clevo_fan max   - Set fan to maximum speed (100%)
 *   sudo ./clevo_fan auto  - Return fan to automatic control
 *   sudo ./clevo_fan N     - Set fan to N% (0-100)
 *
 * Based on reverse-engineered EC port information from clevo-indicator.
 * This utility writes directly to EC ports to control fan behavior.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/io.h>

#define EC_SC 0x66      // EC Status/Command port
#define EC_DATA 0x62    // EC Data port

#define EC_SC_IBF 0x02  // Input Buffer Full
#define EC_SC_OBF 0x01  // Output Buffer Full

// Clevo EC commands - from clevo-indicator reverse engineering
#define CLEVO_FAN_CMD_BASE 0x99

// Fan IDs
#define FAN_CPU 0x01
#define FAN_GPU 0x02

// Special values
#define FAN_AUTO 0x00
#define FAN_FULL 0xFF   // 255 = 100%

static int ec_wait_ibf_clear(void) {
    int timeout = 5000;
    while ((inb(EC_SC) & EC_SC_IBF) && timeout > 0) {
        usleep(100);
        timeout--;
    }
    return timeout > 0 ? 0 : -1;
}

static int ec_wait_obf_set(void) {
    int timeout = 5000;
    while (!(inb(EC_SC) & EC_SC_OBF) && timeout > 0) {
        usleep(100);
        timeout--;
    }
    return timeout > 0 ? 0 : -1;
}

static int ec_send_command(unsigned char cmd, unsigned char data1, unsigned char data2) {
    // Send command byte
    if (ec_wait_ibf_clear() < 0) {
        fprintf(stderr, "Timeout waiting for IBF clear (cmd)\n");
        return -1;
    }
    outb(cmd, EC_SC);
    
    // Send first data byte (fan ID)
    if (ec_wait_ibf_clear() < 0) {
        fprintf(stderr, "Timeout waiting for IBF clear (data1)\n");
        return -1;
    }
    outb(data1, EC_DATA);
    
    // Send second data byte (duty cycle)
    if (ec_wait_ibf_clear() < 0) {
        fprintf(stderr, "Timeout waiting for IBF clear (data2)\n");
        return -1;
    }
    outb(data2, EC_DATA);
    
    return 0;
}

static int set_fan_duty(int fan_id, int duty) {
    // Duty: 0 = auto, 1-255 = manual duty cycle
    unsigned char duty_byte = (unsigned char)(duty & 0xFF);
    
    printf("Setting fan %d to duty %d (0x%02X)...\n", fan_id, duty, duty_byte);
    
    if (ec_send_command(CLEVO_FAN_CMD_BASE, fan_id, duty_byte) < 0) {
        fprintf(stderr, "Error: Failed to send EC command\n");
        return -1;
    }
    
    return 0;
}

void print_usage(const char *prog) {
    printf("Usage: %s <max|auto|0-100>\n", prog);
    printf("  max    - Set both fans to maximum speed (100%%)\n");
    printf("  auto   - Return fans to automatic control\n");
    printf("  0-100  - Set fans to specific percentage\n");
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        print_usage(argv[0]);
        return 1;
    }
    
    if (geteuid() != 0) {
        fprintf(stderr, "Error: This program must be run as root\n");
        return 1;
    }
    
    // Get I/O port access
    if (iopl(3) != 0) {
        perror("iopl");
        fprintf(stderr, "Error: Failed to get I/O privilege level\n");
        return 1;
    }
    
    int ret = 0;
    int duty;
    
    if (strcmp(argv[1], "max") == 0) {
        printf("Setting fans to maximum speed...\n");
        duty = FAN_FULL;
    } else if (strcmp(argv[1], "auto") == 0) {
        printf("Setting fans to automatic control...\n");
        duty = FAN_AUTO;
    } else {
        char *endptr;
        long val = strtol(argv[1], &endptr, 10);
        if (*endptr != '\0' || val < 0 || val > 100) {
            print_usage(argv[0]);
            return 1;
        }
        // Convert percentage to 0-255 range
        duty = (int)(val * 255 / 100);
        printf("Setting fans to %ld%% (%d/255)...\n", val, duty);
    }
    
    // Set CPU fan
    if (set_fan_duty(FAN_CPU, duty) < 0) {
        ret = 1;
    }
    
    // Set GPU fan (if present)
    if (set_fan_duty(FAN_GPU, duty) < 0) {
        // GPU fan might not exist, don't fail
        printf("Note: GPU fan control may not be available\n");
    }
    
    if (ret == 0) {
        printf("Fan control command sent successfully.\n");
    }
    
    return ret;
}
