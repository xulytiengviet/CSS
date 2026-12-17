#include "../composer.h"
#include <string>
#include <fstream>
#include <iostream>
#include <codecvt>
#include <locale>
#include <cassert>
using namespace cvss;
static std::wstring_convert<std::codecvt_utf8_utf16<char16_t>,char16_t> utf8;
static void type(Composer& c, std::u16string& doc, char k) {
    auto e=c.feed(k);
    if (e.pass) {
        if (k=='\b') doc.pop_back();
        else doc+=k;
    } else {
        assert(e.erase<=int(doc.size()));
        doc.resize(doc.size()-e.erase);
        doc+=e.insert.data;
    }
}
int main(int argc,char** argv) {
    Composer c;
    std::u16string doc;
    for(char key:std::string("Tizb Vidf.")) {
        if(key==' '||key=='.') { doc+=key; c.reset(); }
        else type(c,doc,key);
    }
    assert(doc==u"Tiếng Việt.");
    c.reset(); doc.clear();
    for(char key:std::string("helloWorld")) type(c,doc,key);
    assert(doc==u"helloWorld");
    if(argc!=2) return 2;
    std::ifstream input(argv[1]);
    std::string s; int total=0, mismatches=0;
    while (std::getline(input,s)) {
        auto word=s.substr(0,s.find('\t'));
        auto want=s.substr(s.find('\t')+1);
        doc=u"|"; c.reset();
        for(auto k:word) type(c,doc,k);
        if(utf8.to_bytes(doc)!="|"+want && ++mismatches<=12)
            std::cout<<word<<" -> "<<utf8.to_bytes(doc)<<" expected "<<want<<"\n";
        for(size_t i=0;i<word.size();++i) type(c,doc,'\b');
        assert(doc==u"|");
        ++total;
    }
    std::cout<<total<<" input / backspace cases, "<<mismatches<<" mismatches\n";
    return mismatches || total!=58314;
}
