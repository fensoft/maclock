#include "plus_feeds.h"
#include <cstring>
#include <string_view>

namespace
{
using Text = std::string_view;

Text localName(Text name)
{
    const size_t colon = name.find(':');
    return colon == Text::npos ? name : name.substr(colon + 1);
}

uint32_t reference(Text key)
{
    if (key == "amp") return '&';
    if (key == "lt") return '<';
    if (key == "gt") return '>';
    if (key == "quot") return '"';
    if (key == "apos") return 39;
    if (key.size() < 2 || key[0] != '#') return 0;
    const unsigned base = key[1] == 'x' ? 16 : 10;
    uint32_t code = 0;
    for (size_t i = base == 16 ? 2 : 1; i < key.size(); ++i)
    {
        const char c = key[i];
        unsigned digit = c >= '0' && c <= '9' ? c - '0' :
            c >= 'a' && c <= 'f' ? c - 'a' + 10 :
            c >= 'A' && c <= 'F' ? c - 'A' + 10 : 16;
        if (digit >= base) return 0;
        code = code * base + digit;
        if (code > 0x10ffff) return 0;
    }
    return code >= 0xd800 && code <= 0xdfff ? 0 : code;
}

// Plain text only; never resolve external entities or render linked HTML.
template<size_t N>
void append(char (&dest)[N], Text text, bool literal)
{
    size_t n = strlen(dest);
    while (!text.empty() && n + 1 < N)
    {
        unsigned char c = text.front();
        if (!literal && c == '&')
        {
            const size_t end = text.substr(0, 13).find(';');
            const uint32_t code = end == Text::npos ? 0 : reference(text.substr(1, end - 1));
            if (code)
            {
                text.remove_prefix(end + 1);
                const unsigned bytes = code < 128 ? 1 : code < 2048 ? 2 : code < 65536 ? 3 : 4;
                if (n + bytes >= N) break;
                if (bytes == 1) dest[n++] = code < 32 ? ' ' : static_cast<char>(code);
                else
                {
                    dest[n++] = (bytes == 2 ? 0xc0 : bytes == 3 ? 0xe0 : 0xf0) | (code >> ((bytes - 1) * 6));
                    for (int i = bytes - 2; i >= 0; --i)
                        dest[n++] = 0x80 | ((code >> (i * 6)) & 63);
                }
                continue;
            }
        }
        const unsigned bytes = c < 128 ? 1 : c < 224 ? 2 : c < 240 ? 3 : 4;
        if (bytes > text.size() || n + bytes >= N) break;
        if (c <= 32)
        {
            if (n && dest[n-1] != ' ') dest[n++] = ' ';
        }
        else
        {
            memcpy(dest + n, text.data(), bytes);
            n += bytes;
        }
        text.remove_prefix(bytes);
    }
    dest[n] = 0;
}
}

bool readHeadlines(char *body, uint32_t, int, FeedRows &out)
{
    if (!validFeedText(body)) return false;
    Text input(body), stack[24];
    unsigned depth = 0, item = 0;
    bool root = false;
    FeedRow row;
    out.count = 0;
    auto content = [&](Text text, bool literal) {
        if (!item || depth <= item) return;
        Text field = localName(stack[item]);
        if (field == "title") append(row.title, text, literal);
        if (field == "pubDate" || field == "updated" || field == "date")
            append(row.detail, text, literal);
    };
    while (!input.empty())
    {
        const size_t tag = input.find('<');
        if (tag == Text::npos) break;
        content(input.substr(0, tag), false);
        input.remove_prefix(tag);
        const bool comment = input.substr(0, 4) == "<!--";
        const bool cdata = input.substr(0, 9) == "<![CDATA[";
        if (comment || cdata)
        {
            const size_t end = input.find(comment ? "-->" : "]]>", cdata ? 9 : 4);
            if (end == Text::npos) return false;
            if (cdata) content(input.substr(9, end-9), true);
            input.remove_prefix(end + 3);
            continue;
        }
        if (input.substr(0, 2) == "<!") return false; // no DTDs or entity declarations
        const size_t end = input.find('>');
        if (end == Text::npos || end < 2) return false;
        Text element = input.substr(1, end - 1);
        input.remove_prefix(end + 1);
        if (element.front() == '?') continue;
        const bool close = element.front() == '/';
        if (close) element.remove_prefix(1);
        const Text name = element.substr(0, element.find_first_of(" \r\n\t/"));
        if (name.empty()) return false;
        if (close)
        {
            if (!depth || stack[depth - 1] != name) return false;
            if (depth == item)
            {
                if (row.title[0] && out.count < FeedRows::capacity) out.rows[out.count++] = row;
                item = 0;
            }
            --depth;
            continue;
        }
        const Text local = localName(name);
        if (!depth)
        {
            if (root || (local != "rss" && local != "feed" && local != "RDF")) return false;
            root = true;
        }
        if (element.back() == '/') continue;
        if (depth == 24) return false;
        stack[depth++] = name;
        if (!item && (local == "item" || local == "entry"))
        {
            item = depth;
            row = {};
        }
    }
    return root && depth == 0;
}
