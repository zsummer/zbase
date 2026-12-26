/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#include <string.h>
#include <string>
#include <vector>
#include "test_common.h"
#include "zos_net.h"

s32 test_byte_order()
{
    u16 net16 = zos_net::host_to_net_u16(0x1234);
    unsigned char bytes16[2];
    memcpy(bytes16, &net16, sizeof(bytes16));
    ASSERT_TEST(bytes16[0] == 0x12);
    ASSERT_TEST(bytes16[1] == 0x34);
    ASSERT_TEST(zos_net::net_to_host_u16(net16) == 0x1234);

    u32 net32 = zos_net::host_to_net_u32(0x12345678u);
    unsigned char bytes32[4];
    memcpy(bytes32, &net32, sizeof(bytes32));
    ASSERT_TEST(bytes32[0] == 0x12);
    ASSERT_TEST(bytes32[1] == 0x34);
    ASSERT_TEST(bytes32[2] == 0x56);
    ASSERT_TEST(bytes32[3] == 0x78);
    ASSERT_TEST(zos_net::net_to_host_u32(net32) == 0x12345678u);
    return 0;
}

s32 test_ipv4()
{
    u32 host_order = 0;
    ASSERT_TEST(zos_net::parse_ipv4("127.0.0.1", host_order) == zos_status::kOk);
    ASSERT_TEST(host_order == 0x7F000001u);
    ASSERT_TEST(zos_net::is_loopback_ipv4(host_order));
    std::string text;
    ASSERT_TEST(zos_net::format_ipv4(host_order, text) == zos_status::kOk);
    ASSERT_TEST(text == "127.0.0.1");

    ASSERT_TEST(zos_net::parse_ipv4("0.0.0.0", host_order) == zos_status::kOk);
    ASSERT_TEST(host_order == 0);
    ASSERT_TEST(!zos_net::is_loopback_ipv4(host_order));
    ASSERT_TEST(zos_net::parse_ipv4("255.255.255.255", host_order) == zos_status::kOk);
    ASSERT_TEST(host_order == 0xFFFFFFFFu);

    ASSERT_TEST(zos_net::parse_ipv4("", host_order) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_net::parse_ipv4("1.2.3", host_order) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_net::parse_ipv4("1.2.3.4.5", host_order) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_net::parse_ipv4("1.2.3.256", host_order) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_net::parse_ipv4("1.2.3.a", host_order) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_net::parse_ipv4("1.2.3.4 ", host_order) == zos_status::kInvalidArgument);
    return 0;
}

s32 test_ipv6()
{
    zos_net::ip_address address;
    std::string text;

    ASSERT_TEST(zos_net::parse_ip("::", address) == zos_status::kOk);
    ASSERT_TEST(zos_net::format_ip(address, text) == zos_status::kOk);
    ASSERT_TEST(text == "::");
    ASSERT_TEST(!zos_net::is_loopback(address));

    ASSERT_TEST(zos_net::parse_ip("::1", address) == zos_status::kOk);
    ASSERT_TEST(zos_net::format_ip(address, text) == zos_status::kOk);
    ASSERT_TEST(text == "::1");
    ASSERT_TEST(zos_net::is_loopback(address));

    ASSERT_TEST(zos_net::parse_ip("2001:db8::1", address) == zos_status::kOk);
    ASSERT_TEST(zos_net::format_ip(address, text) == zos_status::kOk);
    ASSERT_TEST(text == "2001:db8::1");
    ASSERT_TEST(!zos_net::is_loopback(address));

    ASSERT_TEST(zos_net::parse_ip("2001:0db8:0000:0000:0000:0000:0002:0001", address) == zos_status::kOk);
    ASSERT_TEST(zos_net::format_ip(address, text) == zos_status::kOk);
    ASSERT_TEST(text == "2001:db8::2:1");

    ASSERT_TEST(zos_net::parse_ip("::ffff:192.0.2.1", address) == zos_status::kOk);
    ASSERT_TEST(zos_net::format_ip(address, text) == zos_status::kOk);
    ASSERT_TEST(text == "::ffff:c000:201");

    ASSERT_TEST(zos_net::parse_ip("127.0.0.1", address) == zos_status::kOk);
    ASSERT_TEST(address.family == zos_net::kIpv4);
    ASSERT_TEST(zos_net::is_loopback(address));
    ASSERT_TEST(zos_net::format_ip(address, text) == zos_status::kOk);
    ASSERT_TEST(text == "127.0.0.1");

    ASSERT_TEST(zos_net::parse_ip("1::2::3", address) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_net::parse_ip("1:2:3", address) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_net::parse_ip("gggg::1", address) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_net::parse_ip("1:2:3:4:5:6:7:8:9", address) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_net::parse_ip("", address) == zos_status::kInvalidArgument);
    return 0;
}

s32 test_interfaces_and_iovec()
{
    std::vector<zos_net::interface_address> addresses;
    ASSERT_TEST(zos_net::list_interface_addresses(addresses) == zos_status::kOk);
    for (size_t index = 0; index < addresses.size(); ++index)
    {
        ASSERT_TEST(!addresses[index].name.empty());
        std::string text;
        ASSERT_TEST(zos_net::format_ip(addresses[index].address, text) == zos_status::kOk);
        ASSERT_TEST(!text.empty());
    }

    char buffer[4] = { 1, 2, 3, 4 };
    zos_net::iovec iov = { buffer, 3 };
    ASSERT_TEST(iov.iov_base == buffer);
    ASSERT_TEST(iov.iov_len == 3);
    return 0;
}

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;
    ztest_init();
    ASSERT_TEST(test_byte_order() == 0);
    ASSERT_TEST(test_ipv4() == 0);
    ASSERT_TEST(test_ipv6() == 0);
    ASSERT_TEST(test_interfaces_and_iovec() == 0);
    LogInfo() << "all test finish .";
    return 0;
}
