#pragma once
#include "magic_enum.hpp"
#include <bits/stdc++.h>
using namespace std;
using vs = vector<string>;
using mss = map<string, string>;
using pss_t = pair<string, size_t>;
using vpss_t = vector<pss_t>;
enum class Symbol_ID: size_t{};
enum class Rule_ID: size_t{};
static const size_t INVALID = static_cast<size_t>(-1);
static const Symbol_ID INVALID_SYMBOL = static_cast<Symbol_ID>(-1);
static const Rule_ID INVALID_RULE = static_cast<Rule_ID>(-1);
using vS_ID = vector<Symbol_ID>;
using vR_ID = vector<Rule_ID>;
// using s_v = string_view;
using u_msS_ID = unordered_map<string, Symbol_ID>;
using psS_ID = pair<string, Symbol_ID>;
using vpsS_ID = vector<psS_ID>;
#define s_cs_t(x) static_cast<size_t>(x)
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
  ulli n = container.size();
  n = pow(2, n);
  sT temp;
  result.insert(temp);
  for (ulli i = 1; i < n; i++) {
    temp.clear();
    ulli j = i;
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

enum class tokens{ P, T, V, F, PF, C, PV, rV, rT, rU, rF, dV, dT, dU, dF, id, R};
enum class purpose{ t, n, r, s, l, s_s, l_s};
u_msS_ID symbol_map;
vS_ID symbols_offset;
vR_ID rules_offset;
Symbol_ID P_id{0}, T_id{1}, V_id{2}, F_id{3}, PF_id{4};

class node{// AST
  public:
    // inline virtual msTc_i iterator() const = 0;
    // inline virtual string name() const{ return iterator()->first;};
    inline virtual bool is_terminal() const{ return false;}
    // inline virtual tokens sub_type() const{ return iterator()->second;};
    friend ostream& operator<<(ostream& os, const node& obj);
    inline virtual size_t size() const{ return 1;};
    // inline virtual operator string() const = 0;
};
using u_pN = unique_ptr<node>;
class terminal: public node{// Warning: Repitition placeholder can be present in both terminal and non-terminal
  public:
    Symbol_ID id = INVALID_SYMBOL;
    size_t space = 0;
    terminal() = default;
    inline terminal(const Symbol_ID& id = INVALID_SYMBOL, const size_t& space = 0): id(id), space(space){}
    // inline msTc_i iterator() const override{ return its;}
    inline bool is_terminal() const override{ return true;}
    // inline operator string() const override{ return name();}
};
class List;
using u_pL = unique_ptr<List>;
class List{
  public:
    u_pN val;// must not be empty
    u_pL next = nullptr;// If empty, denotes end of production rule
    List() = default;
    inline List(u_pN&& val, u_pL&& next): val(std::move(val)), next(std::move(next)){}
    size_t size() const;
    List* end();// u_pL may be better return type
};
class non_terminal: public node{
  public:
    Rule_ID id = INVALID_RULE;
    u_pL definition = nullptr;// Empty only for null production rule of repitition placeholder
    inline non_terminal(const Rule_ID& id = INVALID_RULE, u_pL&& definition = {}): id(id), definition(std::move(definition)){}
    // inline msTc_i iterator() const override{ return itr->symbol_it;}
    // string signature() const;
    // inline node_type type() const override{ return node_type::n;}
    inline size_t size() const override{
        if(definition) return definition->size();
        return 0;
    }
    // vu_pR generate_rule() const;
    // inline sR_Tc_i find_rule() const{ return ::find_rule(enum_to_string(sub_type()), std::move(generate_rule()));}
    // inline operator string() const override{ return enum_to_string(sub_type());}
};

struct Symbol{
    using enum purpose;
    string name;
    tokens type;
    vS_ID definition;
    vR_ID LHS_rules;
    Rule_ID generating_rule = INVALID_RULE;
    List* AST;

    inline Symbol() = default;
    inline Symbol(const string& name, const tokens& type, vS_ID&& definition = {}, vR_ID&& LHS_rules = {},
        const Rule_ID& generating_rule = INVALID_RULE, List* AST = nullptr): name(name), type(type),
        definition(std::move(definition)), LHS_rules(std::move(LHS_rules)), generating_rule(generating_rule), AST(AST){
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
        if(generating_rule == INVALID_RULE){
            if(definition.empty()){
                if(LHS_rules.empty()) return t;
                return n;
            }
            return r;
        }
        if(AST){
            if(definition.empty()) return s;
            return l;
        }
        if(definition.empty()) return s_s;
        return l_s;
    }
    inline bool operator<(const Symbol& other) const{ return name < other.name;}
    inline friend ostream& operator<<(ostream& os, const Symbol& obj){
        os << obj.name;
        return os;
    }
};
// using u_ms_tS = unordered_map<size_t, Symbol>;
using vS = vector<Symbol>;
vS symbol_table;

struct Production_Rule{
    Symbol_ID LHS;
    vS_ID RHS;
    float priority;
    Symbol_ID owner_symbol = INVALID_SYMBOL;// not invalid only for user-defined rules
    
    Production_Rule() = default;
    inline Production_Rule(const Symbol_ID& LHS, vS_ID&& RHS = {}, const Symbol_ID& owner_symbol = INVALID_SYMBOL,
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
    inline Symbol& symbol() const{ return symbol_table[s_cs_t(LHS)];}
    inline string& LHS_name() const{ return symbol().name;}
    inline tokens& type() const{ return symbol().type;}
    inline vS_ID& definition() const{ return symbol().definition;}
    inline vR_ID& LHS_rules() const{ return symbol().LHS_rules;}
    inline Rule_ID& generating_rule() const{ return symbol().generating_rule;}
    inline List* AST() const{ return symbol().AST;}

    inline bool operator==(const vs& other) const;
};
using vP_R = vector<Production_Rule>;
vP_R rule_table;

inline bool type1(const char& c){// is a letter or number or underscore?
    if(c >= '0' && c <= '9') return true;
    if(c >= 'a' && c <= 'z') return true;
    if(c >=' A' && c <= 'Z') return true;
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
    Token(const Symbol_ID& id, const size_t& space = 0): id(id), space(space){
        // if(LHS >= symbol_table.size()){
        //     cerr << "invalid Symbol ID in token initialisation" << i;
        //     abort();
        // }
    }
    // friend ostream& operator<<(ostream& os, const Token& obj);

    inline Symbol& symbol() const{ return symbol_table[s_cs_t(id)];}
    inline string& name() const{ return symbol().name;}
    inline tokens& type() const{ return symbol().type;}
    inline vS_ID& definition() const{ return symbol().definition;}
    inline vR_ID& LHS_rules() const{ return symbol().LHS_rules;}
    inline Rule_ID& generating_rule() const{ return symbol().generating_rule;}
    inline List* AST() const{ return symbol().AST;}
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


