#pragma once
#include <cmath>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

using std::cerr;
using std::endl;
using std::map;
using std::ostream;
using std::pair;
using std::pow;
using std::runtime_error;
using std::set;
using std::string;
using std::unique_ptr;
using std::unordered_map;
using std::unordered_set;
using std::vector;
using std::min;
using std::max;

#pragma region set
#define sT set<T>
#define ssT set<sT>
template <typename T, typename U>
bool belongs_to(const U& element, const T& container){
    for(auto i:container) if(i == element) return 1;
    return 0;
}
template <typename T, typename U>
bool subset_of(const U& s1, const T& s2){
    for(auto i:s1) if(!belongs_to(i, s2)) return 0;
    return 1;
}
template <typename T>
ssT power_set(const sT& container){
    ssT result;
    size_t n = pow(2, container.size());
    sT temp;
    result.insert(temp);
    for(size_t i=1; i<n; i++){
        temp.clear();
        size_t j = i;
        auto element = container.begin();
        while(j > 1){
            if(j % 2) temp.insert(*element);
            element++;
            j /= 2;
        }
        temp.insert(*element);
        result.insert(temp);
    }
    return result;
}
template <typename T>
sT set_difference(const sT& s1, const sT& s2){
    sT result = s1;
    for(auto& i:s2) result.erase(i);
    return result;
}
template <typename T>
sT set_union(const sT& s1, const sT& s2){
    sT result = s1;
    for(auto& i:s2) result.insert(i);
    return result;
}
template <typename T>
ssT interlying_sets(const sT& s1, const sT& s2){
    ssT result = power_set(set_difference(s2, s1));
    for(auto& i:result) i = set_union(i, s1);
    return result;
}
template <typename T>
ssT maximal_proper_subsets(const sT& s1){
    ssT result;
    sT temp = s1;
    for(auto& i:s1){
        temp.erase(i);
        result.insert(temp);
        temp.insert(i);
    }
    return result;
}
#pragma endregion

using vs_t = vector<size_t>;
using ps_ts = pair<size_t, string>;
using vps_ts = vector<ps_ts>;
using pvs_tvs_t = pair<vs_t, vs_t>;
using u_mss_t = unordered_map<string, size_t>;

enum class stype{c, nv, av, fm, tm, fs, ts, rm, fo, rs, fos, pv, pu, pt, pf, dv, du, dt, df, R, Pv, Pf, ot, on};

struct symbol{
    using enum stype;
    string name;
    stype type;
    symbol(const string& name, const stype& type = on);
    friend ostream& operator<<(ostream& os, const symbol& obj);
};
using vS = vector<symbol>;

struct production_rule{
    size_t LHS;
    vs_t RHS;
    float priority;
    production_rule(const size_t& LHS, const vs_t& RHS, float priority = 0.0f);
    bool operator<(const production_rule& other) const;
};
using mPs_t = map<production_rule, size_t>;
using mPs_tc_i = mPs_t::const_iterator;
using vmPs_tc_i = vector<mPs_tc_i>;

extern vS symbol_table;
extern u_mss_t symbol_map;
extern u_mss_t pre_defined_map;
extern vmPs_tc_i rule_table;
extern mPs_t rule_map;
extern unordered_map<size_t, vs_t> rule_slot_placeholders;
extern unordered_map<size_t, vector<pair<size_t, size_t>>> cr_patterns;

bool type1(const char& c);
vps_ts split(const string& str);
pvs_tvs_t lexer(const string& input, vS& sym_table, const bool& name_arg = true);
vs_t create_production_rule_RHS(const vs_t& parse_string, bool allow_distinct = false);

// O(1) classification helpers on concrete stype variants
inline bool is_function_like(stype t){
    return t == stype::fm || t == stype::tm || t == stype::fs || t == stype::ts;
}
inline bool is_relation_like(stype t){
    return t == stype::rm || t == stype::fo || t == stype::rs || t == stype::fos;
}
inline bool is_schema_type(stype t){
    return t == stype::fs || t == stype::ts || t == stype::rs || t == stype::fos;
}
inline bool is_term_or_term_schema(size_t sym_id){
    stype t = symbol_table[sym_id].type;
    return t == stype::c || t == stype::tm || t == stype::ts;
}
inline bool is_formula_or_formula_schema(size_t sym_id){
    stype t = symbol_table[sym_id].type;
    return t == stype::fo || t == stype::fos;
}
inline bool is_provable_formula_symbol(size_t sym_id){
    return is_formula_or_formula_schema(sym_id);
}
