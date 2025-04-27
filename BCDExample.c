// Review source code for Mkmemefs: pbcd() + fill_superblock()

#include <stdio.h>
#include <stdint.h>
#include <time.h>

/**
 * @brief Converts an integer (0–99) to BCD format.
 *
 * @param num
 * @return uint8_t:  0xFF for invalid input (>99).
 */
uint8_t to_bcd(uint8_t num) {
	if (num > 99) return 0xFF;
	return ((num / 10) << 4) | (num % 10);
}


/**
 * @brief Fills a MEMEfs-style 8-byte timestamp array using the current UTC time.
 *    	Format: [century, year, month, day, hour, minute, second, unused]
 *
 * @param bcd_time
 */
void generate_memefs_timestamp(uint8_t bcd_time[8]) {
	time_t now = time(NULL);
	struct tm utc;
	gmtime_r(&now, &utc); // UTC time (MEMEfs uses UTC, not localtime)

	int full_year = utc.tm_year + 1900;
	bcd_time[0] = to_bcd(full_year / 100); 	// Century
	bcd_time[1] = to_bcd(full_year % 100); 	// Year within century
	bcd_time[2] = to_bcd(utc.tm_mon + 1);  	// Month (0-based in tm)
	bcd_time[3] = to_bcd(utc.tm_mday);     	// Day
	bcd_time[4] = to_bcd(utc.tm_hour);     	// Hour
	bcd_time[5] = to_bcd(utc.tm_min);      	// Minute
	bcd_time[6] = to_bcd(utc.tm_sec);      	// Second
	bcd_time[7] = 0x00;                         	// Unused (reserved)
}

/// Prints the BCD-encoded timestamp in both hex and human-readable form.
void print_bcd_timestamp(const uint8_t bcd_time[8]) {
	printf("BCD Timestamp (hex): ");
	for (int i = 0; i < 8; ++i)
    	printf("%02X ", bcd_time[i]);
	printf("\n");

	printf("Readable Timestamp (UTC): 20%02X-%02X-%02X %02X:%02X:%02X\n",
       	bcd_time[1], bcd_time[2], bcd_time[3],
       	bcd_time[4], bcd_time[5], bcd_time[6]);
}

int main() {
	uint8_t timestamp[8];
	generate_memefs_timestamp(timestamp);
	print_bcd_timestamp(timestamp);
	return 0;
}
