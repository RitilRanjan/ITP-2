#include <bits/stdc++.h>
using namespace std;
using ui = unsigned int;
using ss = set<string>;
using uc = unsigned char;
using vs = vector<string>;
using vui = vector<ui>;
#define s_cuc static_cast<uc>

ss special_characters = {"(", ")", "∨", "¬", "⇒", "⇔", "∧", "∃", "∀", ","};
ss identifiers = {};
ss constants = {};
ss variables = {};
ss placeholder_variables = {};
ss repeat_variables = {};
ss placeholder_terms = {};
ss repeat_terms = {};
ss placeholder_formulae = {};
ss repeat_formulae = {};
ss placeholder_repeats = {};

inline bool is_normal(const uc& c){
    if(c >= 'A' && c <= 'Z') return true;
    if(c >= 'a' && c <= 'z') return true;
    if(c >= '0' && c <= '9') return true;
    return c == '_';
}
inline size_t utf8_len(const uc& c){
    if(c < 0x80) return 1;
    if((c & 0xE0) == 0xC0) return 2;
    if((c & 0xF0) == 0xE0) return 3;
    if((c & 0xF8) == 0xF0) return 4;
    return 1;
}

class AST;
class token{
  public:
    ui space;
    token(const ui& space): space(space){}
    friend ostream& operator<<(ostream& os, const token& obj){
        os << string(obj);
        return os;
    }
    virtual operator string() const = 0;
};
using vT = vector<token>;
class simple: public token{
  public:
    ss::const_iterator ptr;
    simple(const string& name, const ui& space, const bool& new_allowed = false):
    token(space), ptr(special_characters.find(name)){
        if(ptr == special_characters.end()){

            if(new_allowed) ptr = special_characters.insert(name).first;

            else abort();
        }
    }
    operator string() const override{
        string answer;
        for(ui i=0; i<space; ++i) answer += " ";
        return answer + *ptr;
    }
};
class placeholder: public token{
  public:
    ui index;
    bool Repeat;
    placeholder(const ui& space, const ui& index, const bool& repeat = false): token(space), index(index), Repeat(Repeat){}
};
class var: public placeholder{
    using placeholder::placeholder;
    operator string() const override{
        string answer;
        for(ui i=0; i<space; ++i) answer += " ";
        answer += "?v" + to_string(index);
        if(Repeat) answer += "_";
        return answer;
    }
};
class big: public placeholder{
  public:
    vui var_indices;// may be changed to vector<var*>
    big(const ui& space, const ui& index, const vui& var_indices, const bool& Repeat):
    placeholder(space, index, Repeat), var_indices(var_indices){}
};
class term: public big{
    using big::big;
    operator string() const override{
        string answer;
        for(ui i=0; i<space; ++i) answer += " ";
        answer += "?t" + to_string(index);
        if(Repeat) answer += "_";
        return answer;
    }
};
class formula: public big{
    using big::big;
    operator string() const override{
        string answer;
        for(ui i=0; i<space; ++i) answer += " ";
        answer += "?f" + to_string(index);
        if(Repeat) answer += "_";
        return answer;
    }
};
class repeat: public placeholder{
  public:
    AST scope;
    repeat(const ui& space, const ui& index, string::const_iterator start, string::const_iterator end,
        const bool& Repeat = false, const bool& new_allowed = false): placeholder(space, index, Repeat),
        scope(start, end, new_allowed){}
    repeat(const ui& space, const ui& index, AST&& ast, const bool& Repeat = false): placeholder(space, index, Repeat),
        scope(std::move(ast)){}
    operator string() const override{
        string answer;
        for(ui i=0; i<space; ++i) answer += " ";
        answer += "?(" + string(scope) + ")r" + to_string(index);
        if(Repeat) answer += "_";
        return answer;
    }
};

class AST{
  public:
    vT tokens;
    AST(){};
    vui find_indices() const{
        vui answer;
        bool is_comma = true;
        for(auto& token:tokens){
            is_comma = !is_comma;
            if(is_comma){
                if(token.)
            }
        }
    }
    AST(string::const_iterator start, string::const_iterator end, const bool& new_allowed = false){
        ui space_count = 0;
        string curr;
        for(auto it_prop = start; it_prop != end;){
            uc c = s_cuc(*it_prop);
            if(c == ' '){
                if(!curr.empty()){
                    tokens.emplace_back(simple(curr, space_count, new_allowed));
                    curr.clear();
                    space_count = 0;
                }
                ++space_count;
                ++it_prop;
            }else if(is_normal(c)){
                curr += c;
                ++it_prop;
            }else if(c == '?'){
                if(!curr.empty()){
                    tokens.emplace_back(simple(curr, space_count, new_allowed));
                    curr.clear();
                    space_count = 0;
                }
                ++it_prop;
                AST repeat_scope;
                bool scope_present = false;
                if(*it_prop == '('){
                    scope_present = true;
                    auto start2 = it_prop;
                    ++start2;
                    ui bracket_count = 1;
                    while(bracket_count){
                        ++it_prop;
                        if(*it_prop == ')') --bracket_count;
                        if(*it_prop == '(') ++bracket_count;
                    }
                    repeat_scope = AST(start2, it_prop, new_allowed);
                    ++it_prop;
                }
                char type = *it_prop;
                ++it_prop;
                ui index2 = 0;
                while(*it_prop >= '0' && *it_prop <= '9'){
                    index2 += index2 * 10 + *it_prop - '0';
                    ++it_prop;
                }
                bool Repeat = (it_prop != end && *it_prop == '_');
                if(Repeat) ++it_prop;
                switch(type){
                    case 'r':{
                        if(!scope_present) abort();
                        tokens.emplace_back(repeat(space_count, index2, std::move(repeat_scope), Repeat));
                        break;
                    }
                    case 'v':{
                        if(scope_present) abort();
                        tokens.emplace_back(var(space_count, index2, Repeat));
                        break;
                    }
                    case 't':{
                        tokens.emplace_back(term(space_count, index2, repeat_scope.find_indices(), Repeat));
                    }
                }
            }else{
                ui len = utf8_len(c);
                if(!curr.empty()){
                    tokens.emplace_back(curr, space_count, new_allowed);
                    curr.clear();
                    space_count = 0;
                }
                string u(it_prop, it_prop + len);
                it_prop += len;
                tokens.emplace_back(u, space_count, new_allowed);
            }
        }
        if(!curr.empty()) tokens.emplace_back(curr, space_count, new_allowed);
    }
    AST(const string& input, const bool& new_allowed = false): AST(input.begin(), input.end(), new_allowed){}
    operator string() const{
        string answer = "";
        for(auto& token:tokens) answer += string(token);
        return answer;
    }
    friend ostream& operator<<(ostream& os, const AST& obj){
        os << string(obj);
        return os;
    }
};
