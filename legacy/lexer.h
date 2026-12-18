#pragma once
#include "magic_enum.hpp"
#include <bits/stdc++.h>
using namespace std;
using vs = vector<string>;
using pss = pair<string, string>;
using vpss = vector<pss>;
using pss_t = pair<string, size_t>;
using vpss_t = vector<pss_t>;
using vs_t = vector<size_t>;
using Symbol_ID = size_t;
using Rule_ID = size_t;
using vS_ID = vector<Symbol_ID>;
using u_sS_ID = unordered_set<Symbol_ID>;
// using sS_ID = set<Symbol_ID>;
using ss_t = set<size_t>;
using u_mS_IDss_t = unordered_map<Symbol_ID, ss_t>;
using u_mS_IDvS_ID = unordered_map<Symbol_ID, vS_ID>;
using pu_sS_IDu_sS_ID = pair<u_sS_ID, u_sS_ID>;
using vR_ID = vector<Rule_ID>;
// using s_v = string_view;
using u_msS_ID = unordered_map<string, Symbol_ID>;
using psS_ID = pair<string, Symbol_ID>;
using vpsS_ID = vector<psS_ID>;
#define d_ct_ dynamic_cast<terminal*>
#define d_cn_ dynamic_cast<non_terminal*>
#define d_c_t_ dynamic_cast<const terminal*>
#define d_c_n_ dynamic_cast<const non_terminal*>
#pragma region set
#define sT set<T>
#define ssT set<sT>
template <typename T, typename U>
bool belongs_to(const U &element, const T &container) {
  for (auto i : container)
    if (i == element)
      return 1;
  return 0;
}
template <typename T, typename U> bool subset_of(const U &s1, const T &s2) {
  for (auto i : s1)
    if (!belongs_to(i, s2))
      return 0;
  return 1;
}
template <typename T> ssT power_set(const sT &container) {
  ssT result;
  size_t n = container.size();
  n = pow(2, n);
  sT temp;
  result.insert(temp);
  for (size_t i = 1; i < n; i++) {
    temp.clear();
    size_t j = i;
    auto element = container.begin();
    while (j > 1) {
      if (j % 2)
        temp.insert(*element);
      element++;
      j /= 2;
    }
    temp.insert(*element);
    result.insert(temp);
  }
  return result;
}
template <typename T> sT set_difference(const sT &s1, const sT &s2) {
  sT result = s1;
  for (auto &i : s2)
    result.erase(i);
  return result;
}
template <typename T> sT set_union(const sT &s1, const sT &s2) {
  sT result = s1;
  for (auto &i : s2)
    s1.insert(i);
  return result;
}
template <typename T> ssT interlying_sets(const sT &s1, const sT &s2) {
  ssT result = power_set(set_difference(s2, s1));
  for (auto &i : result)
    i = set_union(i, s1);
  return result;
}
template <typename T> ssT maximal_proper_subsets(const sT &s1) {
  ssT result;
  sT temp = s1;
  for (auto &i : s1) {
    temp.erase(i);
    result.insert(temp);
    temp.insert(i);
  }
  return result;
}
#pragma endregion

static const size_t INVALID = static_cast<size_t>(-1);
static const vS_ID INVALIDv = {};
#define print_enum(x) magic_enum::enum_name(x)
template <typename T>
string enum_to_string(const T& obj){
    ostringstream oss;
    oss << print_enum(obj);
    return oss.str();
}
enum class tokens{ P, T, V, F, PF, C, PV, rV, rT, rU, rF, dV, dT, dU, dF, Id, R};
enum class purpose{ t, n, r, s, l, s_s, l_s, id};
extern u_msS_ID symbol_map;
extern vS_ID symbols_offset;
extern vR_ID rules_offset;
extern Symbol_ID P_id, T_id, V_id, F_id, PF_id;
// u_mS_IDvS_ID definition_table;
class List;
using u_pL = unique_ptr<List>;

inline tokens creating_token(const tokens& input){// TBD
    using enum tokens;
    switch(input){
        case P: return P;
        case PV: case PF: return PF;
        case F: case rF: case dF: return F;
        case Id: return Id;
        case R: return R;
        case V: case rV: case dV: return V;
        default: return T;
    }
}

struct Symbol{
    string name;
    tokens type;
    vS_ID definition;// will be non-empty only for repitition placeholder, long terms/formulae and their scehmas
    vR_ID LHS_rules;// will be empty for terminals, short/long terms/formulae and their schemas
    u_pL AST;// will be empty only for repitition placeholder, non-terminals and schemas
    Rule_ID generating_rule;// will be INVALID only for non-terminals, repitition placeholder and Id type terminals
    
    inline Symbol() = default;
    inline Symbol(const string& name, const tokens& type, vS_ID&& definition = {}, vR_ID&& LHS_rules = {},
        List* AST = nullptr, const Rule_ID& generating_rule = INVALID): name(name), type(type),
        definition(std::move(definition)), LHS_rules(std::move(LHS_rules)), AST(AST), generating_rule(generating_rule){
        // for(auto& i:definition) if(i >= symbol_table.size()){
        //     cerr << "invalid Symbol ID in symbol initialisation" << i;
        //     abort();
        // }
        // for(auto& i:LHS_rules) if(i >= rule_table.size()){
        //     cerr << "invalid Rule ID in rule initialisation" << i;
        //     abort();
        // }
        // Above can be uncommented for debugging
    }
        
    inline purpose purpose() const{
        using enum purpose;
        using enum tokens;
        if(type == Id) return id;
        if(type == R) return r;
        if(generating_rule == INVALID) return n;
        if(type != T && type != F) return t;
        if(definition.empty()){
            if(AST) return s;
            return s_s;
        }
        if(AST) return l;
        return l_s;
    }
    Symbol(Symbol&&) noexcept;
    Symbol& operator=(Symbol&&) noexcept;
    ~Symbol();
    // inline bool operator<(const Symbol& other) const{ return name < other.name;}
    inline friend ostream& operator<<(ostream& os, const Symbol& obj){
        os << obj.name;
        return os;
    }
    bool operator!=(const Symbol& other) const;
    operator string() const;
    void verify() const;
};
// using u_ms_tS = unordered_map<size_t, Symbol>;
using vS = vector<Symbol>;
extern vS symbol_table;

struct Production_Rule{
    Symbol_ID LHS;
    vS_ID RHS;// It must be an exact copy for user-defined objects ??
    float priority;
    Symbol_ID owner_symbol = INVALID;// invalid only for pre-defined rules
    ss_t scoped_var;// positions of scoped variables
    
    Production_Rule() = default;
    inline Production_Rule(const Symbol_ID& LHS, vS_ID&& RHS = {}, const Symbol_ID& owner_symbol = INVALID,
        const float& priority = 0): LHS(LHS), RHS(std::move(RHS)), priority(priority), owner_symbol(owner_symbol){
        // if(LHS >= symbol_table.size()){
        //     cerr << "invalid Symbol ID in rule's LHS initialisation" << i;
        //     abort();
        // }
        // for(auto& i:LHS_rules) if(i >= rule_table.size()){
        //     cerr << "invalid Symbol ID in rule's RHS initialisation" << i;
        //     abort();
        // }
        // Above can be uncommented for debugging
    }
    inline Symbol& symbol() const{ return symbol_table[LHS];}
    inline string& LHS_name() const{ return symbol().name;}
    inline tokens& type() const{ return symbol().type;}
    inline vS_ID& definition() const{ return symbol().definition;}
    inline vR_ID& LHS_rules() const{ return symbol().LHS_rules;}
    inline Rule_ID& generating_rule() const{ return symbol().generating_rule;}
    inline List* AST() const{ return symbol().AST.get();}

    operator string() const;
    inline friend ostream& operator<<(ostream& os, const Production_Rule& obj){
        os << string(obj);
        return os;
    }
    void verify() const;
    // inline bool operator==(const vs& other) const;
};
using vP_R = vector<Production_Rule>;
extern vP_R rule_table;

inline bool type1(const char& c){// is a letter or number or underscore?
    if(c >= '0' && c <= '9') return true;
    if(c >= 'a' && c <= 'z') return true;
    if(c >= 'A' && c <= 'Z') return true;
    if(c == '_') return true;
    return false;
}

struct IteratorHash{// Define a custom hasher for any iterator(works for vector)
    template <typename It>
    size_t operator()(const It& it) const{
        // Hash the address of the element the iterator points to
        return std::hash<const typename It::value_type*>()(&*it);
    }
};

struct Token{// recognised by lexer
    Symbol_ID id;
    size_t space;
    Token() = default;
    Token(const Symbol_ID& id, const size_t& space = 0): id(id), space(space){
        // if(id >= symbol_table.size()){
        //     cerr << "out of bounds Symbol ID in token initialisation" << id;
        //     abort();
        // }
        // if(id == INVALID){
        //     cerr << "invalid Symbol ID in token initialisation" << id;
        //     abort();
        // }
    }
    friend ostream& operator<<(ostream& os, const Token& obj);

    inline Symbol& symbol() const{ return symbol_table[id];}
    inline string& name() const{ return symbol().name;}
    inline tokens& type() const{ return symbol().type;}
    inline vS_ID& definition() const{ return symbol().definition;}
    inline vR_ID& LHS_rules() const{ return symbol().LHS_rules;}
    inline Rule_ID& generating_rule() const{ return symbol().generating_rule;}
    inline List* AST() const{ return symbol().AST.get();}
    inline bool operator<(const Token& other) const{ return name() < other.name();};
};
using vT = vector<Token>;
using u_ms_tT = unordered_map<size_t, Token>;

vT Token_recogniser(const vpss_t& tokens, const bool& will_not_parse);
string tokens_to_string(const vT& tokens);
vT lexer(const string& str, const bool& mode = false);// mode = true only when naming long terms and formulae
vs split(const string& input, const char& ch = ' ');
void initialise_production_rules(const string& RHS, const Symbol_ID& curr);
u_ms_tT remove_repitition_placeholder(vT& tokens);// Its purpose is to strip away any repitition placeholder
// bool rule_less_than(const vR_ID& first, const vR_ID& second);
// terminal symbol_table present in the string because it can't be parsed. Simply stripping will definitely work
// because they are nullable. Once the AST is constructed, they can be reinserted.

//     using enum tokens;
    //     if(belongs_to(type, set({Id, C, rV, rT, rU, rF, dV, dT, dU, dF}))) return INVALIDv;// terminal
    //     if(belongs_to(type, set({P, V, R}))) return _rule;// non-terminal or repitition
    //     if(type == PF){
    //         if(AST) return INVALIDv;// terminal propositional formula
    //         return _rule;// non-terminal propositional formula
    //     }
    //     if(_rule.size() == 1) return INVALIDv;// short/long term/formula or their schema
    //     return _rule;// non-terminal term/formula
    // }
    //     using enum tokens;
    //     if(belongs_to(type, set({Id, R, P, F}))) return INVALID;// non-terminal
    //     if(type == PF){
    //         if(AST) return _rule[0];// terminal propositional formula
    //         return INVALID;// non-terminal propositional formula
    //     }
    //     if(type != T && type != F) return _rule[0];// terminal
    //     if(_rule.size() == 1) return _rule[0];// short/long term/formula or their schema
    //     return INVALID;// non-terminal term/formula
    // }
    // vR_ID& LHS_rules(){// will be empty for terminals, short/long terms/formulae and their schemas
    //     using enum tokens;
    //     if(belongs_to(type, set({Id, C, rV, rT, rU, rF, dV, dT, dU, dF}))){// terminal
    //         cerr << "Error can't modify LHS_rules " << *this;
    //         abort();
    //     }
    //     if(belongs_to(type, set({P, V, R}))) return _rule;// non-terminal or repitition
    //     if(type == PF){
    //         if(AST){// terminal propositional formula
    //             cerr << "Error can't modify LHS_rules " << *this;
    //             abort();
    //         }
    //         return _rule;// non-terminal propositional formula
    //     }
    //     if(_rule.size() == 1){// short/long term/formula or their schema
    //         cerr << "Error can't modify LHS_rules " << *this;
    //         abort();
    //     }
    //     return _rule;// non-terminal term/formula
    // }
    // Rule_ID& generating_rule(){// will be INVALID only for non-terminals, repitition placeholder and Id type terminals
    //     using enum tokens;
    //     if(belongs_to(type, set({Id, R, P, F}))){// non-terminal
    //         cerr << "Error can't modify generating_rule " << *this;
    //         abort();
    //     }
    //     if(type == PF){
    //         if(AST) return _rule[0];// terminal propositional formula
    //         cerr << "Error can't modify generating_rule " << *this;// non-terminal propositional formula
    //         abort();
    //     }
    //     if(type != T && type != F) return _rule[0];// terminal
    //     if(_rule.size() != 1){// non-terminal term/formula
    //         cerr << "Error can't modify generating_rule " << *this;
    //         abort();
    //     }
    //     return _rule[0];// short/long term/formula or their schema
    // }
    
