#include "lexer.h"

vS symbol_table;
u_mss_t symbol_map;
u_mss_t pre_defined_map;
vmPs_tc_i rule_table;
mPs_t rule_map;
unordered_map<size_t, vs_t> rule_slot_placeholders;
unordered_map<size_t, vector<pair<size_t, size_t>>> cr_patterns;

symbol::symbol(const string& name, const stype& type): name(name), type(type){}

ostream& operator<<(ostream& os, const symbol& obj){
    os << obj.name;
    return os;
}

production_rule::production_rule(const size_t& LHS, const vs_t& RHS, float priority)
    : LHS(LHS), RHS(RHS), priority(priority){}

bool production_rule::operator<(const production_rule& other) const{
    if(LHS < other.LHS) return true;
    if(LHS > other.LHS) return false;
    if(RHS < other.RHS) return true;
    if(RHS > other.RHS) return false;
    return priority < other.priority;
}

bool type1(const char& c){// is a letter or number or underscore?
    if(c >= '0' && c <= '9') return true;
    if(c >= 'a' && c <= 'z') return true;
    if(c >= 'A' && c <= 'Z') return true;
    if(c == '_') return true;
    return false;
}

vps_ts split(const string& str){
    vps_ts answer;
    string curr;
    size_t space = 0;
    for(size_t i=0; i<str.size(); ++i){
        const char& c = str[i];
        if(c == '\"') throw runtime_error("\" is not allowed");
        if(c == ' ' || c == '\t'){
            if(!curr.empty()){
                answer.emplace_back(space, curr);
                curr = "";
                space = 1;
            }else ++space;
        }else if(type1(c)) curr += c;
        else{
            if(!curr.empty()){
                answer.emplace_back(space, curr);
                curr = "";
                space = 0;
            }

            size_t expectedLength = 0;// Standard UTF-8 prefix lengths
            if((c & 0x80) == 0x00) expectedLength = 1;
            else if((c & 0xE0) == 0xC0) expectedLength = 2;
            else if((c & 0xF0) == 0xE0) expectedLength = 3;
            else if((c & 0xF8) == 0xF0) expectedLength = 4;
            else throw runtime_error("Invalid UTF-8 leading byte in: " + str);

            curr += str[i];
            for(size_t j=1; j<expectedLength; ++j){
                ++i;
                if(i == str.size() || (str[i] & 0xC0) != 0x80)
                    throw runtime_error("Malformed UTF-8 continuation byte in: " + str);
                curr += str[i];
            }

            answer.emplace_back(space, curr);
            curr = "";
            space = 0;
        }
    }
    if(!curr.empty()) answer.emplace_back(space, curr);
    return answer;
}

pvs_tvs_t lexer(const string& input, vS& sym_table, const bool& name_arg){
    vps_ts tokens = split(input);
    vs_t parse_string, space_sequence;
    for(auto& [space, nickname]:tokens){
        space_sequence.push_back(space);
        auto it = symbol_map.find(nickname);
        if(it == symbol_map.end()){
            if(name_arg){
                parse_string.push_back(sym_table.size());
                symbol_map[nickname] = sym_table.size();
                sym_table.emplace_back(nickname, stype::ot);
            }else throw runtime_error("undefined primitive " + nickname + " in definition argument");
        }else parse_string.push_back(it->second);
    }
    return {space_sequence, parse_string};
}

vs_t create_production_rule_RHS(const vs_t& parse_string, bool allow_distinct){
    using enum stype;
    bool counter = true;
    vs_t answer;
    for(auto& i:parse_string){
        if(i >= symbol_table.size()) throw runtime_error("undefined symbol id");
        switch(symbol_table[i].type){
            case Pv: case Pf: case on:
                throw runtime_error("prohibited symbol in definition arg " + symbol_table[i].name);
            case dv:{
                if(!allow_distinct) throw runtime_error("prohibited symbol in name arg " + symbol_table[i].name);
                counter = false; answer.push_back(pre_defined_map["V"]); break;
            }
            case du:{
                if(!allow_distinct) throw runtime_error("prohibited symbol in name arg " + symbol_table[i].name);
                counter = false; answer.push_back(pre_defined_map["U"]); break;
            }
            case dt:{
                if(!allow_distinct) throw runtime_error("prohibited symbol in name arg " + symbol_table[i].name);
                counter = false; answer.push_back(pre_defined_map["T"]); break;
            }
            case df:{
                if(!allow_distinct) throw runtime_error("prohibited symbol in name arg " + symbol_table[i].name);
                counter = false; answer.push_back(pre_defined_map["F"]); break;
            }
            case pv:{ counter = false; answer.push_back(pre_defined_map["V"]); break; }
            case pu:{ counter = false; answer.push_back(pre_defined_map["U"]); break; }
            case pt:{ counter = false; answer.push_back(pre_defined_map["T"]); break; }
            case pf:{ counter = false; answer.push_back(pre_defined_map["F"]); break; }
            case R:{ answer.push_back(i); break; }
            default:{ counter = false; answer.push_back(i); break; }
        }
    }
    if(counter) throw runtime_error("only repition placeholders will be nullable non-terminals");
    return answer;
}
