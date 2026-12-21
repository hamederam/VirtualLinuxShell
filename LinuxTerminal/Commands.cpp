#include "Commands.h"
#include "File.h"
#include <algorithm>
#include <cctype>
#include <sstream>

std::vector<std::string> tokenize(const std::string& line) {
    std::vector<std::string> tokens;
    std::string token;
    char quote = 0;
    bool escaped = false, active = false;
    for (char c : line) {
        if (escaped) { token += c; escaped = false; active = true; continue; }
        if (c == '\\' && quote != '\'') { escaped = true; active = true; continue; }
        if (quote) { if (c == quote) quote = 0; else token += c; active = true; continue; }
        if (c == '\'' || c == '"') { quote = c; active = true; continue; }
        if (c == ' ' || c == '\t' || c == '\r') {
            if (active) { tokens.push_back(token); token.clear(); active = false; }
        } else { token += c; active = true; }
    }
    if (escaped) token += '\\';
    if (active) tokens.push_back(token);
    return tokens;
}

static bool matchClass(const std::string& p, std::size_t& i, char c) {
    const std::size_t close = p.find(']', i + 1);
    if (close == std::string::npos) return false;
    std::size_t k = i + 1;
    bool negate = false, matched = false;
    if (k < close && (p[k] == '!' || p[k] == '^')) { negate = true; ++k; }
    while (k < close) {
        char first = p[k++];
        if (k + 1 < close && p[k] == '-') {
            ++k; char last = p[k++];
            if (first <= c && c <= last) matched = true;
        } else if (first == c) matched = true;
    }
    i = close;
    return negate ? !matched : matched;
}
bool wildcardMatch(const std::string& p, const std::string& s) {
    std::vector<std::vector<int>> dp(p.size()+1, std::vector<int>(s.size()+1, -1));
    auto rec = [&](auto&& self, std::size_t i, std::size_t j) -> bool {
        int& memo = dp[i][j]; if (memo != -1) return memo != 0;
        bool result = false;
        if (i == p.size()) result = j == s.size();
        else if (p[i] == '*') result = self(self, i+1, j) || (j < s.size() && self(self, i, j+1));
        else if (j < s.size() && p[i] == '?') result = self(self, i+1, j+1);
        else if (j < s.size() && p[i] == '[' && p.find(']', i + 1) != std::string::npos) { std::size_t k=i; bool ok=matchClass(p,k,s[j]); result = ok && self(self,k+1,j+1); }
        else if (j < s.size() && p[i] == s[j]) result = self(self,i+1,j+1);
        memo = result ? 1 : 0; return result;
    };
    return rec(rec, 0, 0);
}

bool PwdCommand::execute(const std::vector<std::string>&, FileSystem& fs, std::istream&, std::ostream& out, std::ostream&) { out << fs.pwd() << '\n'; return true; }
bool CdCommand::execute(const std::vector<std::string>& a, FileSystem& fs, std::istream&, std::ostream&, std::ostream& err) {
    if (a.size()>1) { err << "cd: expected at most one path\n"; return true; }
    std::string e; if (!fs.changeDirectory(a.empty()?"~":a[0],e)) err << e << '\n'; return true;
}
bool LsCommand::execute(const std::vector<std::string>& a, FileSystem& fs, std::istream&, std::ostream& out, std::ostream& err) {
    std::vector<std::string> targets = a.empty()?std::vector<std::string>{"."}:a;
    for (std::size_t x=0;x<targets.size();++x) {
        const std::string& target=targets[x]; Node* node=fs.resolve(target);
        if (node) {
            if (!node->isDirectory()) out << node->name() << '\n';
            else { const auto& ch=static_cast<Directory*>(node)->children(); for (const auto& item:ch) out << item.first << (item.second->isDirectory()?"/":"") << '\n'; }
            continue;
        }
        std::size_t pos=target.find_last_of('/');
        std::string parentPath=pos==std::string::npos?".":(pos==0?"/":target.substr(0,pos));
        std::string pattern=pos==std::string::npos?target:target.substr(pos+1);
        Directory* parent=fs.resolveDirectory(parentPath); bool found=false;
        if (parent) for (const auto& item:parent->children()) if (wildcardMatch(pattern,item.first)) { out<<item.first<<(item.second->isDirectory()?"/":"")<<'\n'; found=true; }
        if (!found) err << "ls: no match: " << target << '\n';
    }
    return true;
}
bool FileCommand::execute(const std::vector<std::string>& a, FileSystem& fs, std::istream&, std::ostream& out, std::ostream& err) {
    if (a.empty() || a.size()>2) { err << "usage: file PATH [TEXT]\n"; return true; }
    Node* n=fs.resolve(a[0]);
    if (n) {
        out << (n->isDirectory()?"directory":"regular file") << ", " << n->size() << " bytes, " << a[0] << '\n';
        return true;
    }
    std::string e; if (!fs.createFile(a[0],a.size()==2?a[1]:"",e)) err<<e<<'\n';
    else out << "created: " << a[0] << '\n';
    return true;
}
bool MvCommand::execute(const std::vector<std::string>& a, FileSystem& fs, std::istream&, std::ostream&, std::ostream& err) {
    if (a.size()!=2) { err<<"usage: mv SOURCE DESTINATION\n"; return true; }
    std::string e; if (!fs.move(a[0],a[1],e)) err<<e<<'\n'; return true;
}
bool NanoCommand::execute(const std::vector<std::string>& a, FileSystem& fs, std::istream& in, std::ostream& out, std::ostream& err) {
    if (a.size()!=1) { err<<"usage: nano PATH\n"; return true; }
    Node* n=fs.resolve(a[0]);
    if (n && n->isDirectory()) { err<<"nano: is a directory: "<<a[0]<<'\n'; return true; }
    std::string content;
    out << "Virtual editor: type text; enter a single . on a line to save.\n";
    std::string line;
    while (std::getline(in,line)) { if (line==".") break; content += line + "\n"; }
    if (!in && line!=".") { err<<"nano: input ended; changes not saved\n"; return true; }
    std::string e;
    if (n) { if (!fs.writeFile(a[0],content,e)) err<<e<<'\n'; }
    else if (!fs.createFile(a[0],content,e)) err<<e<<'\n';
    if (e.empty()) out<<"saved: "<<a[0]<<'\n';
    return true;
}
bool ExitCommand::execute(const std::vector<std::string>&, FileSystem&, std::istream&, std::ostream&, std::ostream&) { return false; }
bool MkdirCommand::execute(const std::vector<std::string>& a, FileSystem& fs, std::istream&, std::ostream&, std::ostream& err) {
    if (a.size()!=1) { err<<"usage: mkdir PATH\n"; return true; }
    std::string e; if (!fs.createDirectory(a[0],e)) err<<e<<'\n'; return true;
}
bool RmCommand::execute(const std::vector<std::string>& a, FileSystem& fs, std::istream&, std::ostream&, std::ostream& err) {
    bool recursive=false; std::string path;
    if (a.size()==1) path=a[0]; else if (a.size()==2 && a[0]=="-r") { recursive=true; path=a[1]; }
    else { err<<"usage: rm [-r] PATH\n"; return true; }
    std::string e; if (!fs.remove(path,recursive,e)) err<<e<<'\n'; return true;
}
void TreeCommand::printTree(const Directory* d, std::ostream& out, const std::string& prefix) const {
    for (const auto& item:d->children()) {
        out<<prefix<<"|-- "<<item.first<<(item.second->isDirectory()?"/":"")<<'\n';
        if (item.second->isDirectory()) printTree(static_cast<const Directory*>(item.second.get()),out,prefix+"|   ");
    }
}
bool TreeCommand::execute(const std::vector<std::string>& a, FileSystem& fs, std::istream&, std::ostream& out, std::ostream& err) {
    if (a.size()>1) { err<<"usage: tree [PATH]\n"; return true; }
    Directory* d=fs.resolveDirectory(a.empty()?".":a[0]);
    if (!d) { err<<"tree: directory not found\n"; return true; }
    out<<(d==fs.root()?"/":d->name()+"/")<<'\n'; printTree(d,out,""); return true;
}
bool HelpCommand::execute(const std::vector<std::string>&, FileSystem&, std::istream&, std::ostream& out, std::ostream&) {
    out<<"Available commands:\n";
    for (const auto& item:*registry_) out<<"  "<<item.second->help()<<'\n';
    return true;
}
