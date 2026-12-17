#pragma once
// C++17. All supported input is ASCII. Output is NFC in the BMP.
namespace cvss {
constexpr int MaxCode = 6, MaxText = 8;
struct Rime { unsigned key; char16_t value[5]; };
static constexpr Rime rimes[] = {
#include "rimes.inc"
};

inline const char16_t* lookup(const char* s) {
    unsigned k = 0;
    for (; *s; ++s) k = k * 27 + (*s - 'a' + 1);
    int lo = 0, hi = int(sizeof(rimes) / sizeof(rimes[0]));
    while (lo < hi) {
        int m = (lo + hi) / 2;
        if (rimes[m].key == k) return rimes[m].value;
        if (rimes[m].key < k) lo = m + 1;
        else hi = m;
    }
    return nullptr;
}
inline int indexOf(const char16_t* set, char16_t c) {
    for (int i=0; set[i]; ++i) if (set[i]==c) return i;
    return -1;
}
inline char16_t upper(char16_t c) {
    if (c >= 'a' && c <= 'z') return c - 32;
    constexpr auto lower = u"àảãáạăằẳẵắặâầẩẫấậèẻẽéẹêềểễếệìỉĩíịòỏõóọôồổỗốộơờởỡớợùủũúụưừửữứựỳỷỹýỵđ";
    constexpr auto caps  = u"ÀẢÃÁẠĂẰẲẴẮẶÂẦẨẪẤẬÈẺẼÉẸÊỀỂỄẾỆÌỈĨÍỊÒỎÕÓỌÔỒỔỖỐỘƠỜỞỠỚỢÙỦŨÚỤƯỪỬỮỨỰỲỶỸÝỴĐ";
    int i=indexOf(lower,c);
    return i<0 ? c : caps[i];
}
struct Text {
    char16_t data[MaxText+1]{};
    int len = 0;
    void add(char16_t c) { data[len++]=c; }
    void append(const char16_t* p) { while (*p) add(*p++); }
};

// An incomplete or unknown syllable stays literal. No guessing from the onset alone.
inline Text render(const char* keys, int n) {
    Text raw;
    if (n<1 || n>MaxCode+1) return raw;
    char code[MaxCode+2]{};
    bool allCaps=true;
    for (int i=0;i<n;++i) {
        char c=keys[i];
        raw.add(c);
        if (c>='A' && c<='Z') code[i]=c+32;
        else { allCaps=false; code[i]=c; }
    }
    if (n>MaxCode) return raw;
    int p=0;
    while (p<n && indexOf(u"aeiouy",code[p])<0) ++p;
    if (p>2 || p==n || n-p>4) return raw;
    char a=code[0], b=code[1];
    if (p==2 && !((b=='h' && (a=='c'||a=='n'||a=='t')) || (a=='t' && b=='r'))) return raw;
    if (p==1 && indexOf(u"bcdfghjklmnqrstvwxz",a)<0) return raw;
    const char16_t* v=lookup(code+p);
    if (!v) return raw;
    Text out;
    const bool front=indexOf(u"iìỉĩíịeèẻẽéẹêềểễếệ",*v)>=0;
    int i=indexOf(u"iìỉĩíị",*v);
    if (!p) {
        if (i>=0 && !(v[0]=='i' && v[1]=='a')) { out.add(u"yỳỷỹýỵ"[i]); ++v; }
    } else if (p==2) {
        out.add(a); out.add(b);
    } else switch (a) {
        case 'd': out.add(u'đ'); break;
        case 'z': out.add('d'); break;
        case 'k': out.append(u"kh"); break;
        case 'f': out.append(u"ph"); break;
        case 'w': out.append(front?u"ngh":u"ng"); break;
        case 'c': out.add(front?'k':'c'); break;
        case 'g': out.append(front?u"gh":u"g"); break;
        case 'q':
            out.append(u"qu");
            if (indexOf(u"uùủũúụ",*v)>=0 && v[1]) ++v;
            break;
        case 'j':
            out.add('g');
            if (i<0) out.add('i');
            else if (v[1] && indexOf(u"mnptc",v[1])<0) { out.add('i'); ++v; }
            break;
        default: out.add(a);
    }
    out.append(v);
    if (keys[0]>='A' && keys[0]<='Z')
        for (int k=0;k<(allCaps?out.len:1);++k) out.data[k]=upper(out.data[k]);
    return out;
}

struct Edit {
    int erase=0;
    Text insert;
    bool pass=true;
};
struct Composer {
    char keys[MaxCode+2]{};
    int n=0;
    bool literal=false;
    Text visible;
    void reset() { *this=Composer{}; }
    // Accept only English letters or Backspace. The caller handles other boundaries.
    Edit feed(char c) {
        if (literal || (c=='\b' && !n)) return {};
        if (c=='\b') keys[--n]=0;
        else keys[n++]=c;
        Text next=render(keys,n);
        int same=0;
        while (same<visible.len && same<next.len && visible.data[same]==next.data[same]) ++same;
        Edit edit;
        edit.erase=visible.len-same;
        for (int i=same;i<next.len;++i) edit.insert.add(next.data[i]);
        edit.pass = c=='\b' ? (edit.erase==1 && !edit.insert.len)
          : (!edit.erase && edit.insert.len==1 && edit.insert.data[0]==c);
        visible=next;
        if (n>MaxCode) { reset(); literal=true; }
        return edit;
    }
};
}
