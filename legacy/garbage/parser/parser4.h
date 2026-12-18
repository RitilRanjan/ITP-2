#include "lexer.h"
enum class node_type{t, n};
enum class terminal_type{id, V, C, PV, PF, rV, rT, rU, rF, dV, dT, dU, dF, r};
enum class non_terminal_type{T, F, R};

class Anode{
  public:
    string name;
    Anode(const string& name = "");
    virtual node_type type() const = 0;
};
using u_pA = unique_ptr<Anode>;
using vu_pA = vector<u_pA>;
using vvu_pA = vector<vu_pA>;
class Aterminal: public Anode{// For terminals, their name can be present in both strings and production rules.
  public:
    terminal_type ttype;
    ui space;
    Aterminal(const terminal_type& ttype, const ui& space = 0, const string& name = "");
    node_type type() const override{ return node_type::t;}
};
class Anon_terminal: public Anode{// For repitition placeholder, its name can be present in production rules,
  public:// but not in strings. For long terms and formulae, their name will neither be present in production
    non_terminal_type ntype;// rules nor strings. For short terms and formulae, their names can be present in both.
    vvu_pA possibilities;// For simplicity, we assume repitition placeholder should have only 1 possibility(recursive).
    Anon_terminal(const non_terminal_type& ntype, const string& name = "", const vvu_pA& possibilities = {});
    node_type type() const override{ return node_type::n;}
};
#define d_cAt_ dynamic_cast<Aterminal*>
#define d_cAn_ dynamic_cast<Anon_terminal*>

Anode* parser(const vS& input, const string& start_symbol);// Earley algorithm with Aycock Horspool approach
void SPPF_to_tokens_helper(Anode* input, vS& answer);
vS SPPF_to_tokens(Anode* input);

class node{
  public:
    string name;
    node(const string& name = "");
    virtual node_type type() const = 0;
};
using u_pN = unique_ptr<node>;
using vu_pN = vector<u_pN>;
class terminal: public node{
  public:
    ui space;
    terminal_type ttype;
    terminal(const terminal_type& ttype, const ui& space = 0, const string& name = "");
    node_type type() const override{ return node_type::t;}
};
class non_terminal: public node{
  public:
    non_terminal_type ntype;
    vu_pN definition;
    non_terminal(const non_terminal_type& ntype, const string& name = "", vu_pN&& definition = {});
    node_type type() const override{ return node_type::n;}
};
using vN_ = vector<node*>;