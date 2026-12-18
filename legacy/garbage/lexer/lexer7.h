#pragma once
#include "magic_enum.hpp"
#include <bits/stdc++.h>
using namespace std;
using ui = unsigned int;
using ss = set<string>;
using uc = unsigned char;
using vs = vector<string>;
using vui = vector<ui>;
using pvsf = pair<vs, float>;
using u_mvsf = unordered_map<vs, float>;
using u_msu_mvsf = unordered_map<string, u_mvsf>;
using mss = map<string, string>;
using psui = pair<string, ui>;
using vpsui = vector<psui>;
#define s_cuc static_cast<unsigned char>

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

enum class terminals { C, V, PV, rV, rT, rU, rF, dV, dT, dU, dF, id, T, F, PF };
enum class non_terminals { P, V, T, F, PF, R };
// enum class definable{T, F, R};
// enum class recognisable{T, F};
enum class node_type { t, n, r }; // terminal, non-terminal or repitition
class node;
using msT = map<string, terminals>;
using msTc_i = msT::const_iterator;
using vmsTc_i = vector<msTc_i>;
using u_pN = unique_ptr<node>;
// using u_msu_pN = unordered_map<string, u_pN>;
// using u_mmsTc_iu_pN = unordered_map<msTc_i, u_pN>;
using smsTc_i = set<msTc_i>;
msT terminal_table; // maps a string to terminal type

class rule_tuple;
using lR_T = list<rule_tuple>;
using lR_Tc_i = lR_T::const_iterator;
using mslR_Tc_i = map<string, lR_Tc_i>;
mslR_Tc_i repitition_table;
using mslR_Tc_ic_i = mslR_Tc_i::const_iterator;

// u_mmsTc_iu_pN definition_table, recogniser_table;// maps symbol iterators to
// its definition(ST, SF, LT, LF, R) and recogniser(LT, LF) smsTc_i
// Proven_Theorems;// stores the symbol iterators of proven formulas

inline bool type1(const char &c) { // is a letter or number or underscore?
  if (c >= '0' && c <= '9')
    return true;
  if (c >= 'a' && c <= 'z')
    return true;
  if (c >= ' A' && c <= 'Z')
    return true;
  if (c == '_')
    return true;
  return false;
}

class symbol { // recognised by lexer
public:
  msTc_i it;
  ui space;
  symbol(const msTc_i &it, const ui &space = 0);
  bool operator<(const symbol &other) const;
  friend ostream &operator<<(ostream &os, const symbol &obj);
  string name() const;
  terminals type() const;
};

class rule_symbol { // used in production rules
public:
  virtual string name() const = 0;
  virtual node_type type() const = 0;
  bool operator==(const rule_symbol &other) const;
  virtual ~rule_symbol() = default;
  friend ostream &operator<<(ostream &os, const rule_symbol &obj);
  inline friend bool operator<(const rule_symbol &first,
                               const rule_symbol &second) {
    return first.name() < second.name();
  }
};
class rule_terminal
    : public rule_symbol { // Warning: repitition placeholder is technically a
                           // non-terminal symbol but since
  using enum node_type;    // it has an iterator so it will fall under
                           // rule_terminal. However there is no terminal
public:      // version of repitition placeholder because that has been already
             // removed by remove_repitition_placeholder().
  msTc_i it; // it->second will be either id or R only
  inline rule_terminal(const msTc_i &it) : it(it) {}
  inline rule_terminal(const string &_name) : it(terminal_table.find(_name)) {
    if (it == terminal_table.end()) {
      cerr << "unrecognised symbol " << _name;
      abort();
    }
  }
  inline string name() const override { return it->first; }
  inline node_type type() const override { return t; }
  inline terminals sub_type() const { return it->second; }
};
class rule_non_terminal : public rule_symbol {
  using enum node_type;
  non_terminals _type;

public:
  inline rule_non_terminal(const non_terminals &_type) : _type(_type) {}
  inline string name() const override { return enum_to_string(_type); }
  inline node_type type() const override { return n; }
};
class rule_repitition : public rule_symbol {
  using enum node_type;
  mslR_Tc_ic_i itr;

public:
  inline rule_repitition(const string &_name)
      : itr(repitition_table.find(_name)) {}
  inline string name() const override { return itr->first; }
  inline node_type type() const override { return r; }
};

struct IteratorHash { // Define a custom hasher for any iterator(works for
                      // vector)
  template <typename It> size_t operator()(const It &it) const {
    // Hash the address of the element the iterator points to
    return std::hash<const typename It::value_type *>()(&*it);
  }
};
struct rule_tuple {
  non_terminals LHS;
  vu_pR RHS;
  float priority;
  // bool type;// 0 for pre-defined and 1 for user-defined
  rule_tuple(const non_terminals &LHS, vu_pR &&RHS, const float &priority = 0)
      : LHS(LHS), RHS(std::move(RHS)), priority(priority) {}
  friend bool operator<(const rule_tuple &first, const rule_tuple &second);
  bool operator==(const vs &input) const;
};

struct term_formula {};

// using pvu_pRf = pair<vu_pR, float>;
// using tvu_pRfu_msTc_i = tuple<vu_pR, float, u_msTc_i>;
// using vpvu_pRf = vector<pvu_pRf>;
// using vtvu_pRfu_msTc_i = vector<tvu_pRfu_msTc_i>;
// using vpvu_pRfc_i = vpvu_pRf::const_iterator;
// using vtvu_pRfu_msTc_ic_i = vtvu_pRfu_msTc_i::const_iterator;
// using u_msvpvu_pRf = unordered_map<string, vpvu_pRf>;
// using u_msvtvu_pRfu_msTc_i = unordered_map<string, vtvu_pRfu_msTc_i>;
// using u_mvpvu_pRfc_iu_msTc_i = unordered_map<vpvu_pRfc_i, u_msTc_i,
// IteratorHash>;
#define d_cRT_ dynamic_cast<rule_terminal *>
#define d_cRN_ dynamic_cast<rule_non_terminal *>
#define m_uR make_unique<rule_symbol>
using vS = vector<symbol>;
using u_pR = unique_ptr<rule_symbol>;
using vu_pR = vector<u_pR>;
// using vR_T = vector<rule_tuple>;
using sR_T = set<rule_tuple>;
using sR_Tc_i = sR_T::const_iterator;
using u_mssR_T = unordered_map<string, sR_T>;
using u_mu_msTc_if = unordered_map<msTc_i, float>;
using u_muiS = unordered_map<ui, symbol>;
using pssR_Tc_i = pair<string, sR_Tc_i>;
using u_mspssR_Tc_i = unordered_map<string, pssR_Tc_i>;
vS lexer(const string &str,
         const bool &mode =
             false); // mode = true only when naming long terms and formulae
void symbol_recogniser(const vS &tokens, const bool &mode);
string tokens_to_string(const vS &tokens);
void initialise_production_rules(const string &LHS, const string &RHS);
vs split(const string &input, const char &ch = ' ');
bool rule_less_than(const vu_pR &first, const vu_pR &second);
u_mssR_T Production_Rules; // maps LHS to production rules
u_mu_msTc_if
    Nullable; // maps symbol iterators(R) to priority of null production
inline sR_Tc_i
find_rule(const string &LHS,
          vu_pR &&RHS) { // Finds iterator for a particular LHS and RHS
  return Production_Rules[LHS].find(rule_tuple(std::move(RHS)));
  // for(auto it=Production_Rules[LHS].begin(); it!=Production_Rules[LHS].end();
  // ++it)
  //     if(rule_same_as(it->RHS, RHS)) return it;
  // return Production_Rules[LHS].end();
}
u_muiS remove_repitition_placeholder(
    vS &tokens); // Its purpose is to strip away any repitition placeholder
// terminal symbols present in the string because it can't be parsed. Simply
// stripping will definitely work because they are nullable. Once the AST is
// constructed, they can be reinserted.
u_mspssR_Tc_i Predefined_Rules;
