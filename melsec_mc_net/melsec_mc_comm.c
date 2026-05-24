/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2022-2026 wqliceman. All rights reserved.
 * Maintainer: iceman <wqliceman@gmail.com>
 */

#include "melsec_mc_comm.h"
#include <errno.h>
#include <limits.h>
#include <string.h>

static bool mc_try_parse_address_number(const char* address, int frombase, int* out_value) {
	char* end_ptr = NULL;
	long parsed_value = 0;

	if (address == NULL || address[0] == '\0' || out_value == NULL) {
		return false;
	}

	errno = 0;
	parsed_value = strtol(address, &end_ptr, frombase);
	if (errno != 0 || end_ptr == address || end_ptr == NULL || *end_ptr != '\0') {
		return false;
	}

	if (parsed_value < 0 || parsed_value > INT_MAX) {
		return false;
	}

	*out_value = (int)parsed_value;
	return true;
}

static bool mc_assign_address_data(melsec_mc_address_data* out_address_data, byte code, byte type, const char* ascii_code, int from_base, const char* real_addr) {
	if (out_address_data == NULL) {
		return false;
	}

	out_address_data->data_type = mc_create_data_type(code, type, ascii_code, from_base);
	return mc_try_parse_address_number(real_addr, out_address_data->data_type.from_base, &out_address_data->address_start);
}

melsec_mc_data_type mc_create_data_type(byte code, byte type, const char* ascii_code, int from_base) {
	melsec_mc_data_type data_type;
	memset((void*)&data_type, 0, sizeof(data_type));
	data_type.data_code = code;
	data_type.data_type = type;
	strcpy(data_type.ascii_code, ascii_code);
	data_type.from_base = from_base;
	return data_type;
}

int mc_convert_string_to_int(const char* address, int frombase) {
	int ret = 0;
	ret = (int)strtol(address, NULL, frombase);
	return ret;
}

bool mc_analysis_address(const char* address, int length, melsec_mc_address_data* out_address_data) {
	if (address == NULL || strlen(address) == 0 || out_address_data == NULL || length <= 0)
		return false;

	memset((void*)out_address_data, 0, sizeof(*out_address_data));
	out_address_data->length = length;
	switch (address[0]) {
	case 'M':
	case 'm': {
		// M intermediate relay
		return mc_assign_address_data(out_address_data, 0x90, 0x01, "M*", 10, address + 1);
	}
	case 'X':
	case 'x': {
		// X input relay
		return mc_assign_address_data(out_address_data, 0x9C, 0x01, "X*", 16, address + 1);
	}
	case 'Y':
	case 'y': {
		// Y output relay
		return mc_assign_address_data(out_address_data, 0x9D, 0x01, "Y*", 16, address + 1);
	}
	case 'D':
	case 'd': {
		// D data register
		return mc_assign_address_data(out_address_data, 0xA8, 0x01, "D*", 10, address + 1);
	}
	case 'W':
	case 'w': {
		// W link register
		return mc_assign_address_data(out_address_data, 0xB4, 0x00, "W*", 16, address + 1);
	}
	case 'L':
	case 'l': {
		// L latch relay
		return mc_assign_address_data(out_address_data, 0x92, 0x01, "L*", 10, address + 1);
	}
	case 'F':
	case 'f': {
		// F annunciator
		return mc_assign_address_data(out_address_data, 0x93, 0x01, "F*", 10, address + 1);
	}
	case 'V':
	case 'v': {
		// V edge relay
		return mc_assign_address_data(out_address_data, 0x94, 0x01, "V*", 10, address + 1);
	}
	case 'B':
	case 'b': {
		// B link relay
		return mc_assign_address_data(out_address_data, 0xA0, 0x01, "B*", 16, address + 1);
	}
	case 'R':
	case 'r': {
		// R file register
		return mc_assign_address_data(out_address_data, 0xAF, 0x01, "R*", 10, address + 1);
	}
	case 'S':
	case 's': {
		if (address[1] == 'N' || address[1] == 'n') {
			// Current value of accumulative timer
			return mc_assign_address_data(out_address_data, 0xC8, 0x00, "SN", 10, address + 2);
		}
		else if (address[1] == 'S' || address[1] == 's') {
			// Contact of accumulative timer
			return mc_assign_address_data(out_address_data, 0xC7, 0x01, "SS", 10, address + 2);
		}
		else if (address[1] == 'C' || address[1] == 'c') {
			// Coil of accumulative timer
			return mc_assign_address_data(out_address_data, 0xC6, 0x01, "SC", 10, address + 2);
		}
		else {
			// S step relay
			return mc_assign_address_data(out_address_data, 0x98, 0x01, "S*", 10, address + 1);
		}
	}
	case 'Z':
	case 'z': {
		if (address[1] == 'R' || address[1] == 'r') {
			// ZR file register area
			return mc_assign_address_data(out_address_data, 0xB0, 0x00, "ZR", 16, address + 2);
		}
		else {
			// Index register
			return mc_assign_address_data(out_address_data, 0xCC, 0x00, "Z*", 10, address + 1);
		}
	}
	case 'T':
	case 't': {
		if (address[1] == 'C' || address[1] == 'c') {
			// Timer coil
			return mc_assign_address_data(out_address_data, 0xC0, 0x01, "TC", 10, address + 2);
		}
		else if (address[1] == 'S' || address[1] == 's') {
			// Timer contact
			return mc_assign_address_data(out_address_data, 0xC1, 0x01, "TS", 10, address + 2);
		}
		else if (address[1] == 'N' || address[1] == 'n') {
			// Timer current value
			return mc_assign_address_data(out_address_data, 0xC2, 0x01, "TN", 10, address + 2);
		}

		return false;
	}
	case 'C':
	case 'c': {
		if (address[1] == 'N' || address[1] == 'n') {
			// Counter current value
			return mc_assign_address_data(out_address_data, 0xC5, 0x01, "CN", 10, address + 2);
		}
		else if (address[1] == 'S' || address[1] == 's') {
			// Counter contact
			return mc_assign_address_data(out_address_data, 0xC4, 0x01, "CS", 10, address + 2);
		}
		else if (address[1] == 'C' || address[1] == 'c') {
			// Counter coil
			return mc_assign_address_data(out_address_data, 0xC3, 0x01, "CC", 10, address + 2);
		}

		return false;
	}
	default:
		return false;
	}
}