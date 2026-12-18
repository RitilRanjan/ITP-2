#include "lexer.h"
enum class node_type{t, m, R};
enum class terminal_type{id, V, C, PV, PF, rV, rT, rU, rF, dV, dT, dU, dF};
enum class main_type{T, F};

class Anode{
  public:
    string name;
    Anode(const string& name = "");
    virtual node_type type() const = 0;
};
using u_pA = unique_ptr<Anode>;
using vu_pA = vector<u_pA>;
using vvu_pA = vector<vu_pA>;
class Aterminal: public Anode{
  public:
    terminal_type ttype;
    ui space;
    Aterminal(const terminal_type& ttype, const ui& space = 0, const string& name = "");
    node_type type() const override{ return node_type::t;}
};
class Anon_terminal: public Anode{
  public:
    vvu_pA possibilities;
    Anon_terminal(const string& name = "", const vvu_pA& possibilities = {});
};
class Arepitition: public Anon_terminal{
  public:
    ui space;
    Arepitition(const ui& space = 0, const string& name = "", const vvu_pA& possibilities = {});
    node_type type() const override{ return node_type::R;}
};
class Amain: public Anon_terminal{
  public:
    main_type mtype;
    Amain(const main_type& mtype, const string& name = "", const vvu_pA& possibilities = {});
    node_type type() const override{ return node_type::m;}
};
#define d_cAt_ dynamic_cast<Aterminal*>
#define d_cAn_ dynamic_cast<Anon_terminal*>
#define d_cAR_ dynamic_cast<Arepitition*>
#define d_cAm_ dynamic_cast<Amain*>

Anode* parser(const vS& input, const string& start_symbol);// Earley algorithm with Aycock Horspool approach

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
    vu_pN definition;
    non_terminal(const string& name = "", vu_pN&& definition = {});
};
class repitition: public non_terminal{
  public:
    ui spaces;
    repitition(const ui& spaces = 0, const string& name = "", vu_pN&& definition = {});
    node_type type() const override{ return node_type::R;}
};
class main: public non_terminal{
  public:
    main_type mtype;
    main(const main_type& mtype, const string& name = "", vu_pN&& definition = {});
    node_type type() const override{ return node_type::m;}
};
using vN_ = vector<node*>;