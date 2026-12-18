#ifndef Block_List_HPP
#define Block_List_HPP

#include <fstream>
#include <iostream>
#include <string>
#include <cstring>
#include <vector>
#include "MemoryRiver.hpp"

const int CAP = 630;

class AnyKey
{
private:
    char text[65]{};

public:
    AnyKey() = default;
    explicit AnyKey(const std::string &s)
    {
        std::strncpy(text, s.c_str(), sizeof(text) - 1);
        text[sizeof(text) - 1] = '\0';
    }
    bool operator<(const AnyKey &other) const
    {
        return std::strcmp(text, other.text) < 0;
    }
    bool operator==(const AnyKey &other) const
    {
        return std::strcmp(text, other.text) == 0;
    }
    const char *c_str() const
    {
        return text;
    }
}; // 进行图书检索的关键字

template <class Key, class Value>
struct Entry
{
    Value value;
    Key idx;
    bool operator<(const Entry &x) const
    {
        return idx == x.idx ? value < x.value : idx < x.idx;
    }
    Entry(const Key &idx, const Value &value) : value(value), idx(idx) {}
    Entry() = default;
};

template <class Key, class Value>
class Block_list;

template <class Key, class Value>
class Block
{
private:
    int next = -1; // 存储下一个块的起始地址
    int size = 0;
    Entry<Key, Value> E[CAP + 1];

public:
    friend class Block_list<Key, Value>;
};

template <class Key, class Value>
class Block_list
{
private:
    using Block = ::Block<Key, Value>;
    using Entry = ::Entry<Key, Value>;
    MemoryRiver<Block, 2> file;
    int head;
    int block_cnt;
    int Split_block(int address)
    {
        Block b;
        file.read(b, address);
        int pre_size = b.size / 2;
        Block newb;
        newb.next = b.next;
        newb.size = b.size - pre_size;
        b.size = pre_size;
        std::memcpy(newb.E, b.E + pre_size, newb.size * sizeof(Entry));
        int new_idx = file.write(newb);
        b.next = new_idx;
        file.update(b, address);
        ++block_cnt;
        file.write_info(block_cnt, 2);
        return new_idx;
    } // 如果 b.size >= CAP 进行拆块
    void Merge_block(int address)
    {
        Block L;
        file.read(L, address);
        Block R;
        file.read(R, L.next);
        if (L.size + R.size > CAP)
            return;
        L.next = R.next;
        std::memcpy(L.E + L.size, R.E, R.size * sizeof(Entry));
        L.size += R.size;
        file.update(L, address);
        --block_cnt;
        file.write_info(block_cnt, 2);
    }

public:
    explicit Block_list(const std::string &name) : file(name), head(-1), block_cnt(0)
    {
        std::ifstream probe(name);
        bool existed = probe.good();
        probe.close();
        if (!existed)
        {
            file.initialise(name);
            file.write_info(head, 1);
            file.write_info(block_cnt, 2);
        }
        else
        {
            file.get_info(head, 1);
            file.get_info(block_cnt, 2);
        }
    }
    void Insert(const Key &idx, const Value &value)
    {
        Entry tmp(idx, value);
        int c = head;
        if (head == -1)
        {
            Block b;
            b.size = 1;
            b.E[0] = tmp;
            b.next = -1;
            int idx = file.write(b);
            head = idx;
            block_cnt = 1;
            file.write_info(head, 1);
            file.write_info(block_cnt, 2);
            return;
        }
        else
        {
            Block now;
            file.read(now, head);
            while (now.next != -1 && now.E[now.size - 1] < tmp)
            {
                c = now.next;
                file.read(now, c);
            }
            int L = -1, R = now.size;
            while (L < R - 1)
            {
                int mid = (L + R) / 2;
                if (tmp < now.E[mid])
                    R = mid;
                else
                    L = mid;
            }
            memmove(now.E + L + 2, now.E + L + 1, (now.size - L - 1) * sizeof(Entry));
            now.E[L + 1] = tmp;
            now.size++;
            file.update(now, c);
            if (now.size > CAP)
                Split_block(c);
        }
    }
    void Delete(const Key &idx, const Value &value)
    {
        if (head == -1)
        {
            return;
        }
        Entry tmp(idx, value);
        int c = head;
        int prev = -1;
        Block now;
        file.read(now, head);
        while (now.next != -1 && now.E[now.size - 1] < tmp)
        {
            prev = c;
            c = now.next;
            file.read(now, c);
        }
        if (now.size == 0 || (now.next == -1 && now.E[now.size - 1] < tmp))
            return;
        int L = -1, R = now.size;
        while (L < R - 1)
        {
            int mid = (L + R) / 2;
            if (tmp < now.E[mid])
                R = mid;
            else
                L = mid;
        }
        if (L == -1 || now.E[L] < tmp)
            return;
        std::memmove(now.E + L, now.E + L + 1, (now.size - L - 1) * sizeof(Entry));
        now.size--;
        if (now.size == 0 && now.next == -1)
        {
            if (prev == -1)
            {
                head = -1;
                file.write_info(head, 1);
            }
            else
            {
                Block pre;
                file.read(pre, prev);
                pre.next = -1;
                file.update(pre, prev);
            }
            --block_cnt;
            file.write_info(block_cnt, 2);
            return;
        }
        file.update(now, c);
        if (now.next != -1)
        {
            Merge_block(c);
        }
    }
    std::vector<Value> find(const Key &idx)
    {
        std::vector<Value> ans;
        if (head == -1)
        {
            return ans;
        }
        int c = head;
        Block now;
        file.read(now, c);
        while (now.next != -1 && now.size > 0 && now.E[now.size - 1].idx < idx)
        {
            c = now.next;
            file.read(now, c);
        }
        bool stop = false;
        while (!stop)
        {
            for (int i = 0; i < now.size; ++i)
            {
                if (now.E[i].idx == idx)
                {
                    ans.push_back(now.E[i].value);
                }
                else if (idx < now.E[i].idx)
                {
                    stop = true;
                    break;
                }
            }
            if (stop || now.next == -1)
                break;
            file.read(now, now.next);
        }
        return ans;
    }
    std::vector<Value> GetAllValues()
    {
        std::vector<Value> ans;
        int c = head;
        Block now;
        while (c != -1)
        {
            file.read(now, c);
            for (int i = 0; i < now.size; ++i)
            {
                ans.push_back(now.E[i].value);
            }
            c = now.next;
        }
        return ans;
    }
};
#endif