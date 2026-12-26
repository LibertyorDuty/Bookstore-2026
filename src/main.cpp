/*
请注意，在最后判断一下所有的输入字符是否合法
*/

#include <iostream>
#include <string>
#include <stack>
#include <iomanip>
#include <algorithm>
#include "Block_list.hpp"

void SkipSpaces(const std::string &line, std::size_t &pos)
{
    while (pos < line.size() && line[pos] == ' ')
    {
        ++pos;
    }
}

std::string ReadWord(const std::string &line, std::size_t &pos)
{
    SkipSpaces(line, pos);
    std::string word;
    while (pos < line.size() && line[pos] != ' ')
    {
        word += line[pos];
        ++pos;
    }
    return word;
}

bool Is_valid_string(const std::string &s)
{
    if (s.empty() || s.size() > 30)
        return false;
    for (char c : s)
    {
        if (!(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z') && !(c >= '0' && c <= '9') && c != '_')
            return false;
    }
    return true;
}
bool IsMoney(const std::string &s)
{
    if (s.empty() || s.size() > 13)
        return false;
    if (s.front() == '.' || s.back() == '.')
        return false;
    bool dot = false;
    int cnt = 0;
    for (char c : s)
    {
        if (c == '.')
        {
            if (dot)
                return false;
            dot = true;
        }
        else if (c >= '0' && c <= '9')
        {
            if (dot)
                ++cnt;
            if (cnt > 2)
                return false;
        }
        else
            return false;
    }
    return true;
}
bool IsISBN(const std::string &s)
{
    if (s.empty() || s.size() > 20)
        return false;
    for (char c : s)
    {
        if (c < 33 || c > 126)
            return false;
    }
    return true;
}
struct Trade
{
    double expense;
    double income;
};

struct ACCOUNT
{
    AnyKey userID, password, username;
    int privilege = 0;
};

struct Session
{
    int accountOffset;
    int privilege;
    int current_book = -1;
};

struct BOOK
{
    AnyKey ISBN, name, writer;
    AnyKey Keyword;
    double sell_price;
    long long remain;
    void print_imformation() const
    {
        std::cout << ISBN.c_str() << '\t'
                  << name.c_str() << '\t'
                  << writer.c_str() << '\t' << Keyword.c_str();
        std::cout << '\t' << std::fixed << std::setprecision(2)
                  << sell_price << '\t' << remain << '\n';
    }
    bool HasKeyword(const std::string &keyword) const
    {
        std::string keywords = "|" + std::string(Keyword.c_str()) + "|";
        return keywords.find("|" + keyword + "|") != std::string::npos;
    }
};

bool cmp(const BOOK &a, const BOOK &b)
{
    return a.ISBN < b.ISBN;
}
int trade_cnt;
bool IsPositiveInt(const std::string &s, bool allowzero = false);
int main()
{
    MemoryRiver<Trade> tradeFile("trade.dat");
    MemoryRiver<ACCOUNT> accountFile("account.dat");
    MemoryRiver<BOOK> bookFile("book.dat");
    Block_list<AnyKey, int> usersById("users_by_id.dat");
    Block_list<AnyKey, int> booksByIsbn("books_by_isbn.dat");
    Block_list<AnyKey, int> booksByName("books_by_name.dat");
    Block_list<AnyKey, int> booksByAuthor("books_by_author.dat");
    std::vector<Trade> trade_st;
    std::stack<Session> st;
    std::stack<AnyKey> Isbn;
    std::string line;
    if (!std::ifstream("account.dat"))
    {
        accountFile.initialise();
        ACCOUNT root{AnyKey{"root"}, AnyKey{"sjtu"}, AnyKey{"root"}, 7};
        int offset = accountFile.write(root);
        usersById.Insert(AnyKey{"root"}, offset);
    }
    if (!std::ifstream("book.dat"))
    {
        bookFile.initialise();
    }
    if (!std::ifstream("trade.dat"))
    {
        tradeFile.initialise();
        tradeFile.write_info(0, 1);
    }
    else
    {
        tradeFile.get_info(trade_cnt, 1);
        for (int i = 0; i < trade_cnt; ++i)
        {
            Trade now;
            int offset = 2 * sizeof(int) + i * sizeof(Trade);
            tradeFile.read(now, offset);
            trade_st.push_back(now);
        }
    }
    while (std::getline(std::cin, line))
    {
        bool legal_line = true;
        for (char c : line)
        {
            if (c < 32 || c > 126)
            {
                legal_line = false;
                break;
            }
        }
        if (!legal_line)
        {
            std::cout << "Invalid\n";
            continue;
        }
        bool is_valid = 0;
        std::size_t pos = 0;
        string command = ReadWord(line, pos);
        if (command == "")
            continue; // 空串
        if (command == "quit" || command == "exit")
        {
            SkipSpaces(line, pos);
            if (pos == line.size())
            {
                break;
            }
        }
        else if (command == "su")
        {
            std::string userID = ReadWord(line, pos);
            std::string password = ReadWord(line, pos);
            SkipSpaces(line, pos);
            if (!userID.empty() && pos == line.size())
            {
                std::vector<int> srh = usersById.find(AnyKey{userID});
                if (!srh.empty())
                {
                    int offset = srh[0];
                    ACCOUNT now;
                    accountFile.read(now, offset);
                    int current_Privilege = 0;
                    if (!st.empty())
                    {
                        current_Privilege = st.top().privilege;
                    }
                    if (password.empty())
                    {
                        is_valid = current_Privilege > now.privilege;
                    }
                    else
                    {
                        is_valid = (AnyKey{password} == now.password);
                    }
                    if (is_valid)
                    {
                        Isbn.push(AnyKey(""));
                        st.push({offset, now.privilege});
                        continue;
                    }
                }
            }
        }
        else if (command == "logout")
        {
            SkipSpaces(line, pos);
            if (!st.empty() && pos == line.size())
            {
                st.pop();
                Isbn.pop();
                is_valid = 1;
            }
        }
        else if (command == "register")
        {
            std::string userID = ReadWord(line, pos);
            std::string password = ReadWord(line, pos);
            std::string username = ReadWord(line, pos);
            SkipSpaces(line, pos);
            std::vector<int> now = usersById.find(AnyKey{userID});
            if (now.empty() && Is_valid_string(password) && !username.empty() && username.size() <= 30 && Is_valid_string(userID) && pos == line.size())
            {
                int idx = accountFile.write((ACCOUNT){AnyKey{userID}, AnyKey{password}, AnyKey{username}, 1});
                usersById.Insert(AnyKey{userID}, idx);
                is_valid = 1;
            }
        }
        else if (command == "useradd")
        {
            std::string userID = ReadWord(line, pos);
            std::string password = ReadWord(line, pos);
            std::string Pri = ReadWord(line, pos);
            std::string username = ReadWord(line, pos);
            SkipSpaces(line, pos);
            std::vector<int> now = usersById.find(AnyKey{userID});
            if (now.empty() && Is_valid_string(password) && !username.empty() && Is_valid_string(userID) && username.size() <= 30 && pos == line.size() && !st.empty() && st.top().privilege >= 3 && (Pri == "1" || Pri == "3") && st.top().privilege > Pri[0] - '0')
            {
                int idx = accountFile.write((ACCOUNT){AnyKey{userID}, AnyKey{password}, AnyKey{username}, Pri[0] - '0'});
                usersById.Insert(AnyKey{userID}, idx);
                is_valid = 1;
            }
        }
        else if (command == "passwd")
        {
            std::string userID = ReadWord(line, pos);
            std::string cword = ReadWord(line, pos);
            std::string nword = ReadWord(line, pos);
            SkipSpaces(line, pos);
            if (!st.empty() && st.top().privilege >= 1 && !userID.empty() && pos == line.size() && Is_valid_string(cword))
            {
                std::vector<int> srh = usersById.find(AnyKey{userID});
                if (!srh.empty())
                {
                    int offset = srh[0];
                    ACCOUNT now;
                    accountFile.read(now, offset);
                    int current_Privilege = 0;
                    if (!st.empty())
                    {
                        current_Privilege = st.top().privilege;
                    }
                    if (nword.empty())
                    {
                        nword = cword;
                        if (current_Privilege == 7)
                        {
                            is_valid = 1;
                            now.password = AnyKey(nword);
                            accountFile.update(now, offset);
                        }
                    }
                    else
                    {
                        if (Is_valid_string(nword))
                        {
                            if (AnyKey{cword} == now.password)
                            {
                                is_valid = 1;
                                now.password = AnyKey{nword};
                                accountFile.update(now, offset);
                            }
                        }
                    }
                }
            }
        }
        else if (command == "delete")
        {
            std::string userID = ReadWord(line, pos);
            SkipSpaces(line, pos);
            if (!userID.empty() && pos == line.size() && !st.empty() && st.top().privilege == 7)
            {
                std::vector<int> srh = usersById.find(AnyKey(userID));
                if (!srh.empty())
                {
                    std::stack<Session> tmp = st;
                    bool is_logged = false;
                    while (!tmp.empty())
                    {
                        Session now = tmp.top();
                        if (now.accountOffset == srh[0])
                        {
                            is_logged = 1;
                            break;
                        }
                        tmp.pop();
                    }
                    if (!is_logged)
                    {
                        accountFile.Delete(srh[0]);
                        usersById.Delete(AnyKey(userID), srh[0]);
                        is_valid = 1;
                    }
                }
            }
        }
        else if (command == "show") // 目前版本中 ISBN Bookname Author Keyword 中不带空格
        {
            std::string now = ReadWord(line, pos);
            if (st.empty() || st.top().privilege < 1)
            {
                std::cout << "Invalid\n";
                continue;
            }
            if (now == "finance")
            {
                if (st.top().privilege != 7)
                {
                    std::cout << "Invalid\n";
                    continue;
                }
                std::string c = ReadWord(line, pos);
                int count;
                if (c.empty())
                    count = trade_st.size();
                else if (IsPositiveInt(c, true))
                    count = std::stoi(c);
                else
                {
                    std::cout << "Invalid\n";
                    continue;
                }
                SkipSpaces(line, pos);
                if (count >= 0 && count <= trade_st.size() && pos == line.size())
                {
                    double in = 0, out = 0;
                    for (int i = trade_st.size() - count; i < trade_st.size(); i++)
                    {
                        in += trade_st[i].income;
                        out += trade_st[i].expense;
                    }
                    if (!c.empty() && count == 0)
                        printf("\n");
                    else
                        printf("+ %.2lf - %.2lf\n", in, out);
                    is_valid = 1;
                }
            }
            else
            {
                SkipSpaces(line, pos);
                if (pos < line.size())
                {
                    std::cout << "Invalid\n";
                    continue;
                }
                if (now == "")
                {
                    is_valid = 1;
                    std::vector<int> ans = booksByIsbn.GetAllValues();
                    if (ans.empty())
                        std::cout << '\n';
                    for (auto v : ans)
                    {
                        BOOK now;
                        bookFile.read(now, v);
                        now.print_imformation();
                    }
                }
                else if (now.size() >= 7 && now.substr(0, 6) == "-ISBN=" && IsISBN(now.substr(6)))
                {
                    std::string ctx = now.substr(6);
                    is_valid = 1;
                    std::vector<int> now = booksByIsbn.find(AnyKey(ctx));
                    if (now.empty())
                        std::cout << '\n';
                    else
                    {
                        BOOK cut;
                        bookFile.read(cut, now[0]);
                        cut.print_imformation();
                    }
                }
                else if (now.size() >= 9 && now.substr(0, 7) == "-name=\"" && now.back() == '"')
                {
                    std::string ctx = now.substr(7);
                    ctx.pop_back();
                    if (ctx.empty() || ctx.size() > 60 ||
                        ctx.find('"') != std::string::npos)
                    {
                        printf("Invalid\n");
                        continue;
                    }
                    is_valid = 1;
                    std::vector<int> now = booksByName.find(AnyKey(ctx));
                    if (now.empty())
                        std::cout << '\n';
                    else
                    {
                        std::vector<BOOK> ans;
                        BOOK cut;
                        for (auto v : now)
                        {
                            bookFile.read(cut, v);
                            ans.push_back(cut);
                        }
                        sort(ans.begin(), ans.end(), cmp);
                        for (auto v : ans)
                        {
                            v.print_imformation();
                        }
                    }
                }
                else if (now.size() >= 11 && now.substr(0, 9) == "-author=\"" && now.back() == '"')
                {
                    std::string ctx = now.substr(9);
                    ctx.pop_back();
                    if (ctx.empty() || ctx.size() > 60 ||
                        ctx.find('"') != std::string::npos)
                    {
                        printf("Invalid\n");
                        continue;
                    }
                    std::vector<int> now = booksByAuthor.find(AnyKey(ctx));
                    is_valid = 1;
                    if (now.empty())
                        std::cout << '\n';
                    else
                    {
                        std::vector<BOOK> ans;
                        BOOK cut;
                        for (auto v : now)
                        {
                            bookFile.read(cut, v);
                            ans.push_back(cut);
                        }
                        sort(ans.begin(), ans.end(), cmp);
                        for (auto v : ans)
                        {
                            v.print_imformation();
                        }
                    }
                }
                else if (now.size() >= 12 && now.substr(0, 10) == "-keyword=\"" && now.back() == '"')
                {
                    std::string ctx = now.substr(10);
                    ctx.pop_back();
                    if (ctx.empty() || ctx.size() > 60 || ctx.find('"') != std::string::npos || ctx.find('|') != std::string::npos)
                    {
                        printf("Invalid\n");
                        continue;
                    }
                    std::vector<int> now = booksByIsbn.GetAllValues();
                    bool f = 0;
                    is_valid = 1;
                    for (auto v : now)
                    {
                        BOOK cut;
                        bookFile.read(cut, v);
                        if (cut.HasKeyword(ctx))
                        {
                            cut.print_imformation();
                            f = 1;
                        }
                    }
                    if (!f)
                        printf("\n");
                }
            }
        }
        else if (command == "select")
        {
            std::string now = ReadWord(line, pos);
            SkipSpaces(line, pos);
            if (!st.empty() && st.top().privilege >= 3 && IsISBN(now) && pos == line.size())
            {
                is_valid = 1;
                std::vector<int> ans = booksByIsbn.find(AnyKey(now));
                if (ans.empty())
                {
                    int cut = bookFile.write((BOOK){AnyKey{now}, AnyKey{""}, AnyKey{""}, AnyKey{""}, 0, 0});
                    booksByIsbn.Insert(AnyKey{now}, cut);
                    st.top().current_book = cut;
                }
                else
                    st.top().current_book = ans[0];
            }
        }
        else if (command == "modify") // 目前版本中 ISBN Bookname Author Keyword 中不带空格
        {
            if (st.empty() || st.top().privilege < 3 || st.top().current_book == -1)
            {
                std::cout << "Invalid\n";
                continue;
            }
            int offset = st.top().current_book;
            BOOK oldBook;
            bookFile.read(oldBook, offset);
            BOOK newBook = oldBook;
            SkipSpaces(line, pos);
            bool has_isbn = false, legal = (pos < line.size());
            std::vector<std::string> fields;
            while (pos < line.size())
            {
                std::string option = ReadWord(line, pos);
                size_t equalPos = option.find('=');
                if (equalPos == std::string::npos || equalPos == option.size() - 1)
                {
                    legal = false;
                    break;
                }
                std::string field = option.substr(0, equalPos);
                if (std::find(fields.begin(), fields.end(), field) != fields.end())
                {
                    legal = false;
                    break;
                }
                fields.push_back(field);
                std::string value = option.substr(equalPos + 1);
                if (field == "-name" || field == "-author" || field == "-keyword")
                {
                    if (value.size() < 3 || value.front() != '"' || value.back() != '"')
                    {
                        legal = false;
                        break;
                    }
                    value = value.substr(1, value.size() - 2);
                    if (value.find('"') != std::string::npos ||
                        value.size() > 60)
                    {
                        legal = false;
                        break;
                    }
                }
                if (field == "-ISBN")
                {
                    if (!IsISBN(value))
                    {
                        legal = false;
                        break;
                    }
                    newBook.ISBN = AnyKey{value};
                    has_isbn = 1;
                }
                else if (field == "-name")
                    newBook.name = AnyKey{value};
                else if (field == "-author")
                    newBook.writer = AnyKey{value};
                else if (field == "-keyword")
                {
                    std::vector<std::string> words;
                    std::string tmp;
                    for (char c : value + "|")
                    {
                        if (c == '|')
                        {
                            if (tmp.empty() || std::find(words.begin(), words.end(), tmp) != words.end())
                            {
                                legal = false;
                                break;
                            }
                            words.push_back(tmp);
                            tmp.clear();
                        }
                        else
                            tmp += c;
                    }
                    if (!legal)
                        break;
                    newBook.Keyword = AnyKey{value};
                }
                else if (field == "-price")
                {
                    if (!IsMoney(value))
                    {
                        legal = false;
                        break;
                    }
                    newBook.sell_price = std::stod(value);
                }
                else
                {
                    legal = false;
                    break;
                }
                SkipSpaces(line, pos);
            }
            if (!legal)
            {
                std::cout << "Invalid\n";
                continue;
            }
            if (has_isbn && oldBook.ISBN == newBook.ISBN)
            {
                std::cout << "Invalid\n";
                continue;
            }
            if (!(oldBook.ISBN == newBook.ISBN))
            {
                if (!booksByIsbn.find(newBook.ISBN).empty())
                {
                    std::cout << "Invalid\n";
                    continue;
                }
                booksByIsbn.Delete(oldBook.ISBN, offset);
                booksByIsbn.Insert(newBook.ISBN, offset);
            }
            if (!(oldBook.name == newBook.name))
            {
                if (oldBook.name.c_str() != "")
                    booksByName.Delete(oldBook.name, offset);
                booksByName.Insert(newBook.name, offset);
            }
            if (!(oldBook.writer == newBook.writer))
            {
                if (oldBook.writer.c_str() != "")
                    booksByAuthor.Delete(oldBook.writer, offset);
                booksByAuthor.Insert(newBook.writer, offset);
            }
            bookFile.update(newBook, offset);
            is_valid = true;
        }
        else if (command == "import")
        {
            std::string Quantity = ReadWord(line, pos);
            std::string Totalcost = ReadWord(line, pos);
            SkipSpaces(line, pos);
            if (pos == line.size() && IsPositiveInt(Quantity) && IsMoney(Totalcost))
            {
                int quantity = std::stoi(Quantity);
                double totalcost = std::stod(Totalcost);
                if (!st.empty() && st.top().current_book != -1 && st.top().privilege >= 3 && totalcost > 0)
                {
                    BOOK now;
                    is_valid = 1;
                    bookFile.read(now, st.top().current_book);
                    now.remain += quantity;
                    bookFile.update(now, st.top().current_book);
                    Trade x = {totalcost, 0.0};
                    tradeFile.write(x);
                    trade_st.push_back((Trade){totalcost, 0.0});
                    tradeFile.write_info(++trade_cnt, 1);
                }
            }
        }
        else if (command == "buy")
        {
            std::string isbn = ReadWord(line, pos);
            std::string Quantity = ReadWord(line, pos);
            SkipSpaces(line, pos);
            if (pos == line.size() && IsPositiveInt(Quantity) && IsISBN(isbn) && pos == line.size() && !st.empty() && st.top().privilege >= 1)
            {
                int quantity = std::stoi(Quantity);
                std::vector<int> ans = booksByIsbn.find(AnyKey{isbn});
                if (!ans.empty())
                {
                    BOOK now;
                    bookFile.read(now, ans[0]);
                    double totalcost = now.sell_price * quantity;
                    if (quantity > 0 && now.remain >= quantity)
                    {
                        now.remain -= quantity;
                        bookFile.update(now, ans[0]);
                        Trade x = {0.0, totalcost};
                        tradeFile.write(x);
                        trade_st.push_back((Trade){0.0, totalcost});
                        tradeFile.write_info(++trade_cnt, 1);
                        is_valid = 1;
                        printf("%.2lf\n", totalcost);
                    }
                }
            }
        }
        if (!is_valid)
        {
            std::cout << "Invalid\n";
        }
    }
    return 0;
}
bool IsPositiveInt(const std::string &s, bool allowzero)
{
    if (s.empty() || s.size() > 10)
        return false;

    long long x = 0;
    for (char c : s)
    {
        if (c < '0' || c > '9')
            return false;
        x = x * 10 + c - '0';
        if (x > 2147483647)
            return false;
    }
    return allowzero || x > 0;
}