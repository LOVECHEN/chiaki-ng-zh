// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL

#include <munit.h>

#include "test_log.h"

// 直接包含内部头文件以测试其中的 static 纯计算函数（未用到的网络函数仅产生 unused 警告）
#include "../lib/src/remote/stun.h"

static MunitResult test_addr_is_private(const MunitParameter params[], void *user)
{
	munit_assert_true(stun_addr_is_private("10.0.0.1"));
	munit_assert_true(stun_addr_is_private("192.168.1.5"));
	munit_assert_true(stun_addr_is_private("172.16.0.1"));
	munit_assert_true(stun_addr_is_private("172.31.255.1"));
	munit_assert_true(stun_addr_is_private("fd12:3456::1"));
	munit_assert_true(stun_addr_is_private("FC00::1"));

	munit_assert_false(stun_addr_is_private("100.64.0.1"));
	munit_assert_false(stun_addr_is_private("172.15.0.1"));
	munit_assert_false(stun_addr_is_private("172.32.0.1"));
	munit_assert_false(stun_addr_is_private("172.160.0.1"));
	munit_assert_false(stun_addr_is_private("172.x.0.1"));
	munit_assert_false(stun_addr_is_private("8.8.8.8"));
	munit_assert_false(stun_addr_is_private("fe80::1"));
	munit_assert_false(stun_addr_is_private("2001:db8::1"));
	return MUNIT_OK;
}

typedef struct
{
	const char *addrs[STUN_ALLOCATION_TEST_RESPONSES];
	uint16_t ports[STUN_ALLOCATION_TEST_RESPONSES];
	bool ok;
	int32_t increment;
	uint16_t port;
	const char *address;
} AllocCase;

static void run_case(const AllocCase *c)
{
	uint16_t ports[STUN_ALLOCATION_TEST_RESPONSES];
	char addrs[STUN_ALLOCATION_TEST_RESPONSES][INET6_ADDRSTRLEN];
	memset(addrs, 0, sizeof(addrs));
	for(size_t i = 0; i < STUN_ALLOCATION_TEST_RESPONSES; i++)
	{
		ports[i] = c->ports[i];
		if(c->addrs[i])
			strcpy(addrs[i], c->addrs[i]);
	}
	char address[INET6_ADDRSTRLEN] = {0};
	uint16_t port = 0;
	int32_t increment = 12345;
	bool random_allocation = false;
	bool ok = stun_calc_allocation(get_test_log(), ports, (const char (*)[INET6_ADDRSTRLEN])addrs,
		address, &port, &increment, &random_allocation);
	munit_assert_int(ok, ==, c->ok);
	if(!ok)
		return;
	munit_assert_int32(increment, ==, c->increment);
	munit_assert_uint16(port, ==, c->port);
	munit_assert_string_equal(address, c->address);
}

static MunitResult test_calc_allocation(const MunitParameter params[], void *user)
{
	static const AllocCase cases[] = {
		// 没有响应
		{ { NULL, NULL, NULL, NULL }, { 0, 0, 0, 0 }, false, 0, 0, NULL },
		// 只有 1 个响应：无法判断增量
		{ { "1.1.1.1", NULL, NULL, NULL }, { 4000, 0, 0, 0 }, true, 0, 4000, "1.1.1.1" },
		// 4 次同地址、递增
		{ { "1.1.1.1", "1.1.1.1", "1.1.1.1", "1.1.1.1" }, { 1000, 1002, 1004, 1006 }, true, 2, 1006, "1.1.1.1" },
		// 4 次同地址、递减：增量必须是 -1（旧实现存成 uint16_t 得到 65535）
		{ { "1.1.1.1", "1.1.1.1", "1.1.1.1", "1.1.1.1" }, { 5000, 4999, 4998, 4997 }, true, -1, 4997, "1.1.1.1" },
		// 第 1、4 次同地址：跨 3 次请求
		{ { "1.1.1.1", "2.2.2.2", "3.3.3.3", "1.1.1.1" }, { 100, 7, 9, 106 }, true, 2, 106, "1.1.1.1" },
		// 第 2、3 次同地址（第 1、4 次不同）
		{ { "1.1.1.1", "2.2.2.2", "2.2.2.2", "4.4.4.4" }, { 1, 50, 53, 9 }, true, 3, 9, "4.4.4.4" },
		// 第 2、4 次同地址（第 1、3 次不同）
		{ { "1.1.1.1", "2.2.2.2", "3.3.3.3", "2.2.2.2" }, { 1, 50, 9, 54 }, true, 2, 54, "2.2.2.2" },
		// 第 3、4 次同地址
		{ { "1.1.1.1", "2.2.2.2", "3.3.3.3", "3.3.3.3" }, { 1, 2, 100, 104 }, true, 4, 104, "3.3.3.3" },
	};
	for(size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
		run_case(&cases[i]);
	return MUNIT_OK;
}

MunitTest tests_stun[] = {
	{
		"/addr_is_private",
		test_addr_is_private,
		NULL,
		NULL,
		MUNIT_TEST_OPTION_NONE,
		NULL
	},
	{
		"/calc_allocation",
		test_calc_allocation,
		NULL,
		NULL,
		MUNIT_TEST_OPTION_NONE,
		NULL
	},
	{ NULL, NULL, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL }
};
