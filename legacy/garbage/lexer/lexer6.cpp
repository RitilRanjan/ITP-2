#pragma once
#include "lexer.h"

/*
bool type1id(const string& str){// is a sequence of letters, numbers and underscores?
    for(auto& c:str) if(!type1(c)) return false;
    return true;
}
bool type2id(const string& str){// is a single unicode character?
    if(str.empty()) return false;
    uc firstByte = s_cuc(str[0]);// Get the very first byte to determine the expected character byte-length
    size_t expectedLength = 0;
    // Determine sequence length using standard UTF-8 prefix patterns
    
    if((firstByte & 0x80) == 0x00) expectedLength = 1;// Standard ASCII range: 0xxxxxxx
    else if((firstByte & 0xE0) == 0xC0) expectedLength = 2;// 110xxxxx 10xxxxxx
    else if((firstByte & 0xF0) == 0xE0) expectedLength = 3;// 1110xxxx 10xxxxxx 10xxxxxx
    else if((firstByte & 0xF8) == 0xF0) expectedLength = 4;// 11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
    else return false;// Invalid UTF-8 leading byte configuration
    if(str.length() != expectedLength) return false;
    
    // Validate that all subsequent continuation bytes match the 10xxxxxx pattern
    for(size_t i=1; i<expectedLength; ++i){
        uc byte = s_cuc(str[i]);
        if((byte & 0xC0) != 0x80) return false;// Malformed continuation byte detected
    }
    return true;
}
*/

symbol::symbol(const msTc_i& it, const ui& space = 0): it(it), space(space){}
string symbol::name() const{ return it->first;}
tokens symbol::type() const{ return it->second;}
bool symbol::operator<(const symbol& other) const{ return name() < other.name();}
ostream& operator<<(ostream& os, const symbol& obj){
    os << obj.name();
    return os;
}

vS symbol_recogniser(const vpsui& tokens, const bool& mode){// mode = true only when naming long terms and formulae
    using enum tokens;
    vS answer;
    for(auto& token:tokens){
        auto it = symbol_table.find(token.first);
        if(it == symbol_table.end()){
            if(!mode){
                cerr << "unrecognised token " << token.first;
                abort();
            }else answer.emplace_back(symbol_table.insert({token.first, id}), token.second);
        }else if(it->second == LT){
            cerr << "long term name not allowed " << token.first;
            abort();
        }else if(it->second == LF){
            cerr << "long formula name not allowed " << token.first;
            abort();
        }else if(it->second == PF || it->second == V){
            cerr << "forbidden token types(non-terminals)";
            abort();
        }
        answer.emplace_back(it, token.second);
    }
    return answer;
}
vS lexer(const string& str, const bool& mode = false){// mode = true only when naming long terms and formulae
    vpsui answer;
    string curr;
    ui space;
    for(ui i=0; i<curr.size(); ++i){
        const char& c = str[i];
        if(c == ' '){
            if(!curr.empty()){
                answer.emplace_back(curr, space);
                curr = "";
                space = 1;
            }else ++space;
        }else if(type1(c)) curr += c;
        else{
            if(!curr.empty()){
                answer.emplace_back(curr, space);
                curr = "";
                space = 0;
            }

            size_t expectedLength = 0;// Determine sequence length using standard UTF-8 prefix patterns
            if((c & 0x80) == 0x00) expectedLength = 1;// Standard ASCII range: 0xxxxxxx
            else if((c & 0xE0) == 0xC0) expectedLength = 2;// 110xxxxx 10xxxxxx
            else if((c & 0xF0) == 0xE0) expectedLength = 3;// 1110xxxx 10xxxxxx 10xxxxxx
            else if((c & 0xF8) == 0xF0) expectedLength = 4;// 11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
            else{
                cerr << "Invalid UTF-8 leading byte configuration " << c << " at position " << i 
                << endl << "full string: " << str;
                abort();
            }

            // Validate that all subsequent continuation bytes match the 10xxxxxx pattern
            curr += str[i];
            for(size_t j=1; j<expectedLength; ++j){
                ++i;
                if((str[i] & 0xC0) != 0x80){
                    cerr << "Malformed continuation byte detected " << c << " at position " << i 
                    << endl << "full string: " << str;
                    abort();
                }
                curr += str[i];
            }

            answer.emplace_back(curr, space);
            curr = "";
            space = 0;
        }
    }
    return symbol_recogniser(answer, mode);
}
string tokens_to_string(const vS& tokens){// reverse of lexer
    string answer;
    for(auto& token:tokens){
        for(ui i=0; i<token.space; ++i) answer += " ";
        answer += token.name();
    }
    return answer;
}
vs split(const string& input, const char& ch = ' '){// split by a particular character(like python)
    vs answer;
    string curr;
    for(auto& c:input){
        if(c == ch && !curr.empty()){
            answer.push_back(curr);
            curr = "";
        }
        if(c != ch) curr += c;
    }
    return answer;
}
void initialise_production_rules(const string& LHS, const string& RHS){// Called when program starts
    vs input;
    string curr;
    for(auto& c:RHS){
        if(c == ' ') continue;
        if(c != '|') curr += c;
        else{
            input.push_back(curr);
            curr = "";
        }
    }
    Production_Rules.insert({LHS, {}});
    for(auto& str:input){
        vu_pR temp1;
        string temp2;
        for(auto& token:split(str)){
            temp1.emplace_back(token);
            temp2 += token;
        }
        Predefined_Rules[temp2] = {LHS, Production_Rules[LHS].emplace(std::move(temp1), 0, symbol_table.end()).first};
    }
}

bool rule_symbol::operator==(const rule_symbol& other) const{ return name() == other.name();}
ostream& operator<<(ostream& os, const rule_symbol& obj){
    os << obj.name();
    return;
}
bool rule_less_than(const vu_pR& first, const vu_pR& second){
    auto it1 = first.begin();
    auto it2 = second.begin();
    while(it1 != first.end() && it2 != second.end()){
        if(**it1 < **it2) return true;
        if(**it2 < **it1) return false;
        ++it1;
        ++it2;
    }
    if(it2 == second.end()) return false;
    return true;
}
bool rule_same_as(const vu_pR& first, const vu_pR& second){
    return !rule_less_than(first, second) && !rule_less_than(second, first);
}
bool operator<(const rule_tuple& first, const rule_tuple& second){ return rule_less_than(first.RHS, second.RHS);}
bool rule_tuple::operator==(const vs& input) const{
    if(input.size() != RHS.size()) return false;
    for(ui i=0; i<input.size(); ++i) if(input[i] != RHS[i]->name()) return false;
    return true;
}
u_muiS remove_repitition_placeholder(vS& tokens){// CHECK ONCE; while reinserting in AST, insert from left to right
    using enum tokens;
    u_muiS answer;
    ui curr = 0;
    for(ui i=0; i<tokens.size(); ++i){
        tokens[curr] = tokens[i];
        if(tokens[i].type() == R) answer[i] = tokens[i];
        else ++curr;
    }
    tokens.resize(curr);
    return answer;
}

