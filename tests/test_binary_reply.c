#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "melsec_mc_bin.h"
#include "melsec_mc_bin_private.h"
#include "thread_safe.h"
#include "melsec_helper.h"
#include "melsec_mc_bin_batch.h"
#include "melsec_mc_ascii.h"

static void peer_reply(int fd[2], const byte* reply, int length)
{
	assert(socketpair(AF_UNIX, SOCK_STREAM, 0, fd) == 0);
	if (length > 0)
		assert(send(fd[1], reply, length, 0) == length);
	assert(shutdown(fd[1], SHUT_WR) == 0);
}

static void close_pair(int fd[2])
{
	close(fd[0]);
	close(fd[1]);
}

static void truncated_replies(void)
{
	const int lengths[] = { 3, 0x6a02, 0xffff };
	for (unsigned int n = 0; n < sizeof(lengths) / sizeof(lengths[0]); n++) {
		byte reply[11] = { 0xd0, 0, 0, 0xff, 0xff, 3, 0, 0, 0, 0, 0 };
		reply[7] = (byte)lengths[n];
		reply[8] = (byte)(lengths[n] >> 8);
		for (int op = 0; op < 8; op++) {
			int fd[2];
			peer_reply(fd, reply, sizeof(reply));
			short value = 0;
			bool bit = false;
			char* type = NULL;
			byte_array_info input = { 0 };
			mc_error_code_e ret;
			switch (op) {
			case 0: ret = mc_read_short(fd[0], "D0", &value); break;
			case 1: ret = mc_read_bool(fd[0], "M0", &bit); break;
			case 2: ret = mc_write_bool(fd[0], "M0", true); break;
			case 3:
				input.data = (byte*)calloc(2, 1);
				assert(input.data != NULL);
				input.length = 2;
				ret = write_word_value(fd[0], "D0", 1, input);
				break;
			case 4: ret = mc_remote_run(fd[0]); break;
			case 5: ret = mc_remote_stop(fd[0]); break;
			case 6: ret = mc_remote_reset(fd[0]); break;
			default: ret = mc_read_plc_type(fd[0], &type); break;
			}
			assert(ret == MC_ERROR_CODE_CONNECTION_CLOSED);
			assert(type == NULL);
			close_pair(fd);
		}
	}
}

static void short_replies(void)
{
	const int sizes[] = { 1, 0, 2 };
	for (int n = 0; n < 3; n++) {
		int size = sizes[n];
		byte reply[13] = { 0xd0, 0, 0, 0xff, 0xff, 3, 0, 2, 0, 0, 0, 0x34, 0x12 };
		reply[7] = (byte)(size + 2);
		int fd[2];
		peer_reply(fd, reply, 11 + size);
		short value = 0x5678;
		mc_error_code_e ret = mc_read_short(fd[0], "D0", &value);
		if (size < 2) {
			assert(ret == MC_ERROR_CODE_RESPONSE_HEADER_FAILED);
			assert(value == 0x5678);
		}
		else {
			assert(ret == MC_ERROR_CODE_SUCCESS);
			assert(value == 0x1234);
		}
		close_pair(fd);
	}
}

static void reader_boundaries(void)
{
	byte reply[12] = { 0xd0, 0, 0, 0xff, 0xff, 3, 0, 3, 0, 0, 0, 0x12 };
	for (int size = 0; size <= 12; size++) {
		int fd[2];
		peer_reply(fd, reply, size);
		byte_array_info response = { 0 };
		int count = -1;
		mc_error_code_e ret = mc_read_response(fd[0], &response, &count);
		if (size < 12) {
			assert(ret == MC_ERROR_CODE_CONNECTION_CLOSED);
			assert(response.data == NULL && response.length == 0 && count == 0);
		}
		else {
			assert(ret == MC_ERROR_CODE_SUCCESS && count == 12);
			assert(response.length == 12 && memcmp(response.data, reply, 12) == 0);
		}
		free(response.data);
		close_pair(fd);
	}
}

static void parser_boundaries(void)
{
	byte reply[13] = { 0xd0, 0, 0, 0xff, 0xff, 3, 0, 4, 0, 0, 0, 0x34, 0x12 };
	for (int parser = 0; parser < 2; parser++) {
		for (int size = 1; size <= 13; size++) {
			byte_array_info frame = { reply, size };
			byte_array_info data = { 0 };
			mc_error_code_e ret = parser ? mc_parse_write_response(frame, &data) : mc_parse_read_response(frame, &data);
			if (size < 13) {
				assert(ret == MC_ERROR_CODE_RESPONSE_HEADER_FAILED);
				assert(data.data == NULL && data.length == 0);
			}
			else {
				assert(ret == MC_ERROR_CODE_SUCCESS && data.length == 2);
				assert(memcmp(data.data, reply + 11, 2) == 0);
			}
			free(data.data);
		}
		for (int declared = 0; declared <= 5; declared++) {
			reply[7] = (byte)declared;
			byte_array_info frame = { reply, sizeof(reply) };
			byte_array_info data = { 0 };
			mc_error_code_e ret = parser ? mc_parse_write_response(frame, &data) : mc_parse_read_response(frame, &data);
			assert(ret == (declared == 4 ? MC_ERROR_CODE_SUCCESS : MC_ERROR_CODE_RESPONSE_HEADER_FAILED));
			free(data.data);
		}
		reply[7] = 4;
		for (int field = 0; field < 2; field++) {
			int index = field == 0 ? 0 : 9;
			byte saved = reply[index];
			reply[index] = 1;
			byte_array_info frame = { reply, sizeof(reply) };
			byte_array_info data = { 0 };
			mc_error_code_e ret = parser ? mc_parse_write_response(frame, &data) : mc_parse_read_response(frame, &data);
			assert(ret != MC_ERROR_CODE_SUCCESS && data.data == NULL && data.length == 0);
			reply[index] = saved;
		}
	}
}

static void typed_replies(void)
{
	for (int ascii = 0; ascii < 2; ascii++) {
		for (int op = 0; op < (ascii ? 10 : 12); op++) {
			int expected = op == 0 ? 1 : op <= 2 ? 2 : op <= 4 || op == 7 ? 4 : 8;
			if (op == 9 || op == 10) expected = 4;
			if (op == 11) expected = 3;
			for (int size = 0; size <= expected; size++) {
				if (ascii && op != 0 && op != 11 && size % 2 != 0) continue;
				byte reply[64] = { 0xd0, 0, 0, 0xff, 0xff, 3, 0, 2, 0, 0, 0 };
				int frame_size = 11 + size;
				reply[7] = (byte)(size + 2);
				memset(reply + 11, 0x11, size);
				if (ascii) {
					int payload_size = (op == 0 || op == 11) ? size : size * 2;
					memcpy(reply, "D00000FF03FF0000000000", 22);
					char length[5];
					snprintf(length, sizeof(length), "%04X", payload_size + 4);
					memcpy(reply + 14, length, 4);
					memset(reply + 22, '1', payload_size);
					frame_size = 22 + payload_size;
				}
				int fd[2];
				peer_reply(fd, reply, frame_size);
				union { bool b[3]; short s[2]; ushort u; int32 i; uint32 ui; int64 l; uint64 ul; float f; double d; } value;
				memset(&value, 0x5a, sizeof(value));
				byte before[sizeof(value)];
				memcpy(before, &value, sizeof(value));
				char* text = NULL;
				mc_error_code_e ret;
				switch (op) {
				case 0: ret = ascii ? mc_ascii_read_bool(fd[0], "M0", value.b) : mc_read_bool(fd[0], "M0", value.b); break;
				case 1: ret = ascii ? mc_ascii_read_short(fd[0], "D0", value.s) : mc_read_short(fd[0], "D0", value.s); break;
				case 2: ret = ascii ? mc_ascii_read_ushort(fd[0], "D0", &value.u) : mc_read_ushort(fd[0], "D0", &value.u); break;
				case 3: ret = ascii ? mc_ascii_read_int32(fd[0], "D0", &value.i) : mc_read_int32(fd[0], "D0", &value.i); break;
				case 4: ret = ascii ? mc_ascii_read_uint32(fd[0], "D0", &value.ui) : mc_read_uint32(fd[0], "D0", &value.ui); break;
				case 5: ret = ascii ? mc_ascii_read_int64(fd[0], "D0", &value.l) : mc_read_int64(fd[0], "D0", &value.l); break;
				case 6: ret = ascii ? mc_ascii_read_uint64(fd[0], "D0", &value.ul) : mc_read_uint64(fd[0], "D0", &value.ul); break;
				case 7: ret = ascii ? mc_ascii_read_float(fd[0], "D0", &value.f) : mc_read_float(fd[0], "D0", &value.f); break;
				case 8: ret = ascii ? mc_ascii_read_double(fd[0], "D0", &value.d) : mc_read_double(fd[0], "D0", &value.d); break;
				case 9: ret = ascii ? mc_ascii_read_string(fd[0], "D0", 3, &text) : mc_read_string(fd[0], "D0", 3, &text); break;
				case 10: ret = mc_read_short_batch(fd[0], "D0", 2, value.s); break;
				default: ret = mc_read_bool_batch(fd[0], "M0", 3, value.b); break;
				}
				int required = op == 11 ? 2 : expected;
				if (size != required) {
					assert(ret == MC_ERROR_CODE_RESPONSE_HEADER_FAILED);
					assert(memcmp(before, &value, sizeof(value)) == 0 && text == NULL);
				}
				else {
					assert(ret == MC_ERROR_CODE_SUCCESS);
					if (op == 9) assert(text != NULL && strlen(text) == 3);
				}
				mc_free_string(text);
				close_pair(fd);
			}
		}
	}
}

static void bool_writes(void)
{
	for (int size = 1; size <= 6; size++) {
		bool values[6] = { true, true, true, true, true, true };
		byte reply[11] = { 0xd0, 0, 0, 0xff, 0xff, 3, 0, 2, 0, 0, 0 };
		int fd[2];
		peer_reply(fd, reply, sizeof(reply));
		assert(mc_write_bool_batch(fd[0], "M0", size, values) == MC_ERROR_CODE_SUCCESS);
		byte request[24];
		int length = 21 + (size + 1) / 2;
		assert(recv(fd[1], request, length, MSG_WAITALL) == length);
		assert(request[19] == size);
		for (int n = 0; n < (size + 1) / 2; n++)
			assert(request[21 + n] == (n * 2 + 1 < size ? 0x11 : 0x10));
		close_pair(fd);
	}
	assert(mc_write_bool(1, "invalid", true) == MC_ERROR_CODE_PARSE_ADDRESS_FAILED);
	assert(mc_write_short(1, "invalid", 1) == MC_ERROR_CODE_PARSE_ADDRESS_FAILED);
}

static void input_boundaries(void)
{
	melsec_mc_address_data address;
	assert(mc_analysis_address("D16777215", 65535, &address));
	assert(!mc_analysis_address("D16777216", 1, &address));
	assert(!mc_analysis_address("D0", 65536, &address));
	byte dummy = 0;
	byte_array_info oversized = { &dummy, INT_MAX };
	byte_array_info command = pack_mc_command(&oversized, 0, 0);
	assert(command.data == NULL && command.length == 0);
	for (int ascii = 0; ascii < 2; ascii++) {
		const int lengths[] = { -1, 0, 65533, INT_MAX };
		for (unsigned int i = 0; i < sizeof(lengths) / sizeof(lengths[0]); i++) {
			char* text = NULL;
			mc_error_code_e ret = ascii ? mc_ascii_read_string(1, "D0", lengths[i], &text) : mc_read_string(1, "D0", lengths[i], &text);
			assert(ret == MC_ERROR_CODE_INVALID_PARAMETER && text == NULL);
			ret = ascii ? mc_ascii_write_string(1, "D0", lengths[i], "x") : mc_write_string(1, "D0", lengths[i], "x");
			assert(ret == MC_ERROR_CODE_INVALID_PARAMETER);
		}
	}
	int32 value = 0;
	assert(mc_read_int32_batch(1, "D0", INT_MAX, &value) == MC_ERROR_CODE_INVALID_PARAMETER);
	assert(mc_write_int32_batch(1, "D0", INT_MAX, &value) == MC_ERROR_CODE_INVALID_PARAMETER);
	short number = 0;
	assert(mc_ascii_read_short(1, "D1000000", &number) == MC_ERROR_CODE_BUILD_CORE_CMD_FAILED);
}

static void invalid_headers(void)
{
	for (int ascii = 0; ascii < 2; ascii++) {
		for (int field = 0; field < 2; field++) {
			byte reply[26] = { 0xd0, 0, 0, 0xff, 0xff, 3, 0, 4, 0, 0, 0, 0x34, 0x12 };
			int length = 13;
			if (ascii) {
				memcpy(reply, "D00000FF03FF00000800001234", 26);
				length = 26;
			}
			if (field == 0) reply[0] = 0;
			else if (ascii) memcpy(reply + 14, "0001", 4);
			else reply[7] = 1;
			int fd[2];
			peer_reply(fd, reply, length);
			short value = 123;
			mc_error_code_e ret = ascii ? mc_ascii_read_short(fd[0], "D0", &value) : mc_read_short(fd[0], "D0", &value);
			assert(ret == MC_ERROR_CODE_RESPONSE_HEADER_FAILED && value == 123);
			close_pair(fd);
		}
	}
}

int main(int argc, char** argv)
{
	assert(mc_thread_safe_init() == MC_ERROR_CODE_SUCCESS);
	if (argc == 1 || strcmp(argv[1], "truncated") == 0) truncated_replies();
	if (argc == 1 || strcmp(argv[1], "short") == 0) short_replies();
	if (argc == 1 || strcmp(argv[1], "reader") == 0) reader_boundaries();
	if (argc == 1 || strcmp(argv[1], "parser") == 0) parser_boundaries();
	if (argc == 1 || strcmp(argv[1], "typed") == 0) typed_replies();
	if (argc == 1 || strcmp(argv[1], "bool") == 0) bool_writes();
	if (argc == 1 || strcmp(argv[1], "input") == 0) input_boundaries();
	if (argc == 1 || strcmp(argv[1], "header") == 0) invalid_headers();
	assert(mc_thread_safe_cleanup() == MC_ERROR_CODE_SUCCESS);
	puts("MC binary reply tests passed");
	return 0;
}
