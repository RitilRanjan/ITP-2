#include "lexer.cpp"
using vS = vector<string>;

class symbol{};
class term: public symbol{};
class formula: public symbol{};
class constant: public symbol{};
class variable: public symbol{};
class repeat: public symbol{
  public:
    ui index;
    repeat(const ui& index): index(index){}
};
class identifier: public symbol{
  public:
    ss::const_iterator ptr;
    identifier(const ss::const_iterator ptr): ptr(ptr){}
    identifier(const string& name, const bool& new_allowed):
    ptr(terminal_symbol_table.find(name)){
        if(ptr == terminal_symbol_table.end()){
            if(new_allowed) ptr = terminal_symbol_table.insert(name).first;
            else abort();
        }
    }
};

class production_rule{
  public:
    symbol LHS;
    vS RHS;
    production_rule(const symbol& LHS, const vS& RHS): LHS(LHS), RHS(RHS){}
};