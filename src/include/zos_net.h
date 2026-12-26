/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#pragma once
#ifndef ZOS_NET_H
#define ZOS_NET_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <string>
#include <vector>
#include "zos_status.h"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifdef OI
#pragma push_macro("OI")
#undef OI
#define ZOS_NET_RESTORE_OI
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#ifdef ZOS_NET_RESTORE_OI
#pragma pop_macro("OI")
#undef ZOS_NET_RESTORE_OI
#endif
#if defined(_MSC_VER)
#pragma comment(lib, "iphlpapi.lib")
#endif
#else
#include <ifaddrs.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#endif

class zos_net
{
public:
    enum ip_family
    {
        kIpv4 = 4,
        kIpv6 = 6,
    };

    struct ip_address
    {
        ip_family family;
        unsigned char bytes[16];
    };

    struct interface_address
    {
        std::string name;
        ip_address address;
    };

    struct iovec
    {
        void* iov_base;
        size_t iov_len;
    };

    static bool host_is_big_endian();
    static u16 swap_u16(u16 value);
    static u32 swap_u32(u32 value);
    static u16 host_to_net_u16(u16 value);
    static u16 net_to_host_u16(u16 value);
    static u32 host_to_net_u32(u32 value);
    static u32 net_to_host_u32(u32 value);
    static s32 parse_ipv4(const char* text, u32& host_order);
    static s32 format_ipv4(u32 host_order, std::string& out);
    static s32 parse_ipv6(const char* text, ip_address& out);
    static s32 parse_ip(const char* text, ip_address& out);
    static s32 format_ipv6(const ip_address& address, std::string& out);
    static s32 format_ip(const ip_address& address, std::string& out);
    static bool is_loopback_ipv4(u32 host_order);
    static bool is_loopback(const ip_address& address);
    static s32 list_interface_addresses(std::vector<interface_address>& out);

private:
    static int hex_value(char ch);
    static s32 parse_ipv6_side(const std::string& side, bool allow_ipv4, std::vector<u16>& groups);
#if defined(_WIN32)
    static s32 wide_to_narrow(const wchar_t* text, std::string& out);
#endif
};

inline bool zos_net::host_is_big_endian()
{
    u16 probe = 0x0100;
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&probe);
    return bytes[0] == 0x01;
}

inline u16 zos_net::swap_u16(u16 value)
{
    return static_cast<u16>((value << 8) | (value >> 8));
}

inline u32 zos_net::swap_u32(u32 value)
{
    return static_cast<u32>((value << 24) | ((value & 0x0000FF00u) << 8) |
                            ((value & 0x00FF0000u) >> 8) | (value >> 24));
}

inline u16 zos_net::host_to_net_u16(u16 value)
{
    if (host_is_big_endian())
    {
        return value;
    }
    return swap_u16(value);
}

inline u16 zos_net::net_to_host_u16(u16 value)
{
    if (host_is_big_endian())
    {
        return value;
    }
    return swap_u16(value);
}

inline u32 zos_net::host_to_net_u32(u32 value)
{
    if (host_is_big_endian())
    {
        return value;
    }
    return swap_u32(value);
}

inline u32 zos_net::net_to_host_u32(u32 value)
{
    if (host_is_big_endian())
    {
        return value;
    }
    return swap_u32(value);
}

inline s32 zos_net::parse_ipv4(const char* text, u32& host_order)
{
    if (text == nullptr || text[0] == '\0')
    {
        return zos_status::kInvalidArgument;
    }
    u32 result = 0;
    const char* cursor = text;
    for (int part = 0; part < 4; ++part)
    {
        if (*cursor < '0' || *cursor > '9')
        {
            return zos_status::kInvalidArgument;
        }
        u32 value = 0;
        int digits = 0;
        while (*cursor >= '0' && *cursor <= '9')
        {
            value = value * 10 + static_cast<u32>(*cursor - '0');
            ++digits;
            if (digits > 3 || value > 255)
            {
                return zos_status::kInvalidArgument;
            }
            ++cursor;
        }
        result = (result << 8) | value;
        if (part < 3)
        {
            if (*cursor != '.')
            {
                return zos_status::kInvalidArgument;
            }
            ++cursor;
        }
    }
    if (*cursor != '\0')
    {
        return zos_status::kInvalidArgument;
    }
    host_order = result;
    return zos_status::kOk;
}

inline s32 zos_net::format_ipv4(u32 host_order, std::string& out)
{
    char buffer[32];
    int written = snprintf(buffer, sizeof(buffer), "%u.%u.%u.%u",
                           static_cast<unsigned>((host_order >> 24) & 0xFF),
                           static_cast<unsigned>((host_order >> 16) & 0xFF),
                           static_cast<unsigned>((host_order >> 8) & 0xFF),
                           static_cast<unsigned>(host_order & 0xFF));
    if (written < 0 || written >= static_cast<int>(sizeof(buffer)))
    {
        return zos_status::kSystemError;
    }
    out.assign(buffer, static_cast<size_t>(written));
    return zos_status::kOk;
}

inline int zos_net::hex_value(char ch)
{
    if (ch >= '0' && ch <= '9')
    {
        return ch - '0';
    }
    if (ch >= 'a' && ch <= 'f')
    {
        return ch - 'a' + 10;
    }
    if (ch >= 'A' && ch <= 'F')
    {
        return ch - 'A' + 10;
    }
    return -1;
}

inline s32 zos_net::parse_ipv6_side(const std::string& side, bool allow_ipv4, std::vector<u16>& groups)
{
    if (side.empty())
    {
        return zos_status::kOk;
    }
    size_t pos = 0;
    while (pos <= side.size())
    {
        size_t colon = side.find(':', pos);
        bool is_last = colon == std::string::npos;
        std::string token = is_last ? side.substr(pos) : side.substr(pos, colon - pos);
        if (token.empty())
        {
            return zos_status::kInvalidArgument;
        }
        if (token.find('.') != std::string::npos)
        {
            if (!allow_ipv4 || !is_last)
            {
                return zos_status::kInvalidArgument;
            }
            u32 ipv4 = 0;
            s32 ret = parse_ipv4(token.c_str(), ipv4);
            if (ret != zos_status::kOk)
            {
                return ret;
            }
            groups.push_back(static_cast<u16>((ipv4 >> 16) & 0xFFFF));
            groups.push_back(static_cast<u16>(ipv4 & 0xFFFF));
        }
        else
        {
            if (token.size() > 4)
            {
                return zos_status::kInvalidArgument;
            }
            u16 value = 0;
            for (size_t index = 0; index < token.size(); ++index)
            {
                int digit = hex_value(token[index]);
                if (digit < 0)
                {
                    return zos_status::kInvalidArgument;
                }
                value = static_cast<u16>((value << 4) | static_cast<u16>(digit));
            }
            groups.push_back(value);
        }
        if (is_last)
        {
            break;
        }
        pos = colon + 1;
        if (pos > side.size())
        {
            return zos_status::kInvalidArgument;
        }
    }
    return zos_status::kOk;
}

inline s32 zos_net::parse_ipv6(const char* text, ip_address& out)
{
    if (text == nullptr || text[0] == '\0')
    {
        return zos_status::kInvalidArgument;
    }
    std::string value(text);
    size_t double_colon = value.find("::");
    if (double_colon != std::string::npos)
    {
        if (value.find("::", double_colon + 2) != std::string::npos)
        {
            return zos_status::kInvalidArgument;
        }
    }
    std::vector<u16> left_groups;
    std::vector<u16> right_groups;
    if (double_colon == std::string::npos)
    {
        s32 ret = parse_ipv6_side(value, true, left_groups);
        if (ret != zos_status::kOk)
        {
            return ret;
        }
        if (left_groups.size() != 8)
        {
            return zos_status::kInvalidArgument;
        }
    }
    else
    {
        std::string left = value.substr(0, double_colon);
        std::string right = value.substr(double_colon + 2);
        s32 ret = parse_ipv6_side(left, false, left_groups);
        if (ret != zos_status::kOk)
        {
            return ret;
        }
        ret = parse_ipv6_side(right, true, right_groups);
        if (ret != zos_status::kOk)
        {
            return ret;
        }
        if (left_groups.size() + right_groups.size() >= 8)
        {
            return zos_status::kInvalidArgument;
        }
    }
    u16 groups[8];
    memset(groups, 0, sizeof(groups));
    for (size_t index = 0; index < left_groups.size(); ++index)
    {
        groups[index] = left_groups[index];
    }
    if (double_colon != std::string::npos)
    {
        size_t right_start = 8 - right_groups.size();
        for (size_t index = 0; index < right_groups.size(); ++index)
        {
            groups[right_start + index] = right_groups[index];
        }
    }
    out.family = kIpv6;
    memset(out.bytes, 0, sizeof(out.bytes));
    for (size_t index = 0; index < 8; ++index)
    {
        out.bytes[index * 2] = static_cast<unsigned char>((groups[index] >> 8) & 0xFF);
        out.bytes[index * 2 + 1] = static_cast<unsigned char>(groups[index] & 0xFF);
    }
    return zos_status::kOk;
}

inline s32 zos_net::parse_ip(const char* text, ip_address& out)
{
    if (text == nullptr || text[0] == '\0')
    {
        return zos_status::kInvalidArgument;
    }
    if (strchr(text, ':') != nullptr)
    {
        return parse_ipv6(text, out);
    }
    u32 host_order = 0;
    s32 ret = parse_ipv4(text, host_order);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    out.family = kIpv4;
    memset(out.bytes, 0, sizeof(out.bytes));
    out.bytes[0] = static_cast<unsigned char>((host_order >> 24) & 0xFF);
    out.bytes[1] = static_cast<unsigned char>((host_order >> 16) & 0xFF);
    out.bytes[2] = static_cast<unsigned char>((host_order >> 8) & 0xFF);
    out.bytes[3] = static_cast<unsigned char>(host_order & 0xFF);
    return zos_status::kOk;
}

inline s32 zos_net::format_ipv6(const ip_address& address, std::string& out)
{
    u16 groups[8];
    for (size_t index = 0; index < 8; ++index)
    {
        groups[index] = static_cast<u16>((static_cast<u16>(address.bytes[index * 2]) << 8) |
                                         static_cast<u16>(address.bytes[index * 2 + 1]));
    }
    size_t best_start = 0;
    size_t best_length = 0;
    size_t current_start = 0;
    size_t current_length = 0;
    for (size_t index = 0; index < 8; ++index)
    {
        if (groups[index] == 0)
        {
            if (current_length == 0)
            {
                current_start = index;
            }
            ++current_length;
            if (current_length > best_length)
            {
                best_start = current_start;
                best_length = current_length;
            }
        }
        else
        {
            current_length = 0;
        }
    }
    if (best_length < 2)
    {
        best_length = 0;
    }
    out.clear();
    bool need_separator = false;
    size_t index = 0;
    char buffer[8];
    while (index < 8)
    {
        if (best_length >= 2 && index == best_start)
        {
            out += "::";
            index += best_length;
            need_separator = false;
            continue;
        }
        if (need_separator)
        {
            out += ':';
        }
        int written = snprintf(buffer, sizeof(buffer), "%x", static_cast<unsigned>(groups[index]));
        if (written < 0)
        {
            return zos_status::kSystemError;
        }
        out.append(buffer, static_cast<size_t>(written));
        need_separator = true;
        ++index;
    }
    return zos_status::kOk;
}

inline s32 zos_net::format_ip(const ip_address& address, std::string& out)
{
    if (address.family == kIpv4)
    {
        u32 host_order = (static_cast<u32>(address.bytes[0]) << 24) |
                         (static_cast<u32>(address.bytes[1]) << 16) |
                         (static_cast<u32>(address.bytes[2]) << 8) |
                         static_cast<u32>(address.bytes[3]);
        return format_ipv4(host_order, out);
    }
    if (address.family == kIpv6)
    {
        return format_ipv6(address, out);
    }
    return zos_status::kInvalidArgument;
}

inline bool zos_net::is_loopback_ipv4(u32 host_order)
{
    return ((host_order >> 24) & 0xFF) == 127;
}

inline bool zos_net::is_loopback(const ip_address& address)
{
    if (address.family == kIpv4)
    {
        return address.bytes[0] == 127;
    }
    if (address.family == kIpv6)
    {
        for (size_t index = 0; index < 15; ++index)
        {
            if (address.bytes[index] != 0)
            {
                return false;
            }
        }
        return address.bytes[15] == 1;
    }
    return false;
}

#if defined(_WIN32)
inline s32 zos_net::wide_to_narrow(const wchar_t* text, std::string& out)
{
    out.clear();
    if (text == nullptr || text[0] == L'\0')
    {
        return zos_status::kOk;
    }
    int length = static_cast<int>(wcslen(text));
    int size = WideCharToMultiByte(CP_ACP, 0, text, length, nullptr, 0, nullptr, nullptr);
    if (size <= 0)
    {
        return zos_status::kInvalidArgument;
    }
    out.resize(static_cast<size_t>(size));
    int written = WideCharToMultiByte(CP_ACP, 0, text, length, &out[0], size, nullptr, nullptr);
    if (written != size)
    {
        return zos_status::kInvalidArgument;
    }
    return zos_status::kOk;
}
#endif

inline s32 zos_net::list_interface_addresses(std::vector<interface_address>& out)
{
    out.clear();
    std::vector<interface_address> collected;

#if defined(_WIN32)
    ULONG flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
    ULONG size = 0;
    ULONG status = GetAdaptersAddresses(AF_UNSPEC, flags, nullptr, nullptr, &size);
    if (status == ERROR_NO_DATA || size == 0)
    {
        if (status == NO_ERROR || status == ERROR_NO_DATA)
        {
            return zos_status::kOk;
        }
        return zos_status::kSystemError;
    }
    if (status != ERROR_BUFFER_OVERFLOW)
    {
        return zos_status::kSystemError;
    }
    std::vector<unsigned char> buffer(size);
    IP_ADAPTER_ADDRESSES* adapters = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(&buffer[0]);
    status = GetAdaptersAddresses(AF_UNSPEC, flags, nullptr, adapters, &size);
    if (status != NO_ERROR)
    {
        if (status == ERROR_NO_DATA)
        {
            return zos_status::kOk;
        }
        return zos_status::kSystemError;
    }
    for (IP_ADAPTER_ADDRESSES* adapter = adapters; adapter != nullptr; adapter = adapter->Next)
    {
        std::string name;
        s32 ret = wide_to_narrow(adapter->FriendlyName, name);
        if (ret != zos_status::kOk)
        {
            return ret;
        }
        for (IP_ADAPTER_UNICAST_ADDRESS* unicast = adapter->FirstUnicastAddress; unicast != nullptr; unicast = unicast->Next)
        {
            if (unicast->Address.lpSockaddr == nullptr)
            {
                continue;
            }
            const struct sockaddr* sock = unicast->Address.lpSockaddr;
            interface_address item;
            item.name = name;
            memset(&item.address, 0, sizeof(item.address));
            if (sock->sa_family == AF_INET)
            {
                if (unicast->Address.iSockaddrLength < sizeof(struct sockaddr_in))
                {
                    continue;
                }
                const struct sockaddr_in* ipv4 = reinterpret_cast<const struct sockaddr_in*>(sock);
                item.address.family = kIpv4;
                memcpy(item.address.bytes, &ipv4->sin_addr, 4);
                collected.push_back(item);
            }
            else if (sock->sa_family == AF_INET6)
            {
                if (unicast->Address.iSockaddrLength < sizeof(struct sockaddr_in6))
                {
                    continue;
                }
                const struct sockaddr_in6* ipv6 = reinterpret_cast<const struct sockaddr_in6*>(sock);
                item.address.family = kIpv6;
                memcpy(item.address.bytes, &ipv6->sin6_addr, 16);
                collected.push_back(item);
            }
        }
    }
#else
    struct ifaddrs* list = nullptr;
    if (getifaddrs(&list) != 0)
    {
        return zos_status::kSystemError;
    }
    for (struct ifaddrs* item = list; item != nullptr; item = item->ifa_next)
    {
        if (item->ifa_addr == nullptr || item->ifa_name == nullptr)
        {
            continue;
        }
        interface_address address;
        address.name = item->ifa_name;
        memset(&address.address, 0, sizeof(address.address));
        if (item->ifa_addr->sa_family == AF_INET)
        {
            const struct sockaddr_in* ipv4 = reinterpret_cast<const struct sockaddr_in*>(item->ifa_addr);
            address.address.family = kIpv4;
            memcpy(address.address.bytes, &ipv4->sin_addr, 4);
            collected.push_back(address);
        }
        else if (item->ifa_addr->sa_family == AF_INET6)
        {
            const struct sockaddr_in6* ipv6 = reinterpret_cast<const struct sockaddr_in6*>(item->ifa_addr);
            address.address.family = kIpv6;
            memcpy(address.address.bytes, &ipv6->sin6_addr, 16);
            collected.push_back(address);
        }
    }
    freeifaddrs(list);
#endif

    out.swap(collected);
    return zos_status::kOk;
}

#endif
