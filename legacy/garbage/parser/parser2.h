#include "lexer.h"

enum class node_type{id, T, V, C, F, PV, PF, rV, rT, rU, rF, dV, dT, dU, dF, R};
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
    ui space;
    Aterminal(const ui& space = 0, const string& name = "");
    // virtual node_type type() const override{ return node_type::other;}
    virtual ~Aterminal() = 0;
};
class Aconstant: public Aterminal{
    using Aterminal::Aterminal;
    node_type type() const override{ return node_type::C;}
};
class Avariable: public Aterminal{
    using Avariable::Avariable;
    node_type type() const override{ return node_type::V;}
};
class Aidentifier: public Aterminal{
    using Aidentifier::Aidentifier;
    node_type type() const override{ return node_type::id;}
};
class Apropositional_variable: public Aterminal{
    using Apropositional_variable::Apropositional_variable;
    node_type type() const override{ return node_type::PV;}
};
class Apropositional_formula: public Aterminal{
    using Apropositional_formula::Apropositional_formula;
    node_type type() const override{ return node_type::PF;}
};
class Aregular_variable: public Aterminal{
    using Aregular_variable::Aregular_variable;
    node_type type() const override{ return node_type::rV;}
};
class Adistinct_variable: public Aterminal{
    using Adistinct_variable::Adistinct_variable;
    node_type type() const override{ return node_type::dV;}
};
class Aregular_term: public Aterminal{
    using Aregular_term::Aregular_term;
    node_type type() const override{ return node_type::rT;}
};
class Adistinct_term: public Aterminal{
    using Adistinct_term::Adistinct_term;
    node_type type() const override{ return node_type::dT;}
};
class Aregular_non_variable: public Aterminal{
    using Aregular_non_variable::Aregular_non_variable;
    node_type type() const override{ return node_type::rU;}
};
class Adistinct_non_variable: public Aterminal{
    using Adistinct_non_variable::Adistinct_non_variable;
    node_type type() const override{ return node_type::dU;}
};
class Aregular_formula: public Aterminal{
    using Aregular_formula::Aregular_formula;
    node_type type() const override{ return node_type::rF;}
};
class Adistinct_formula: public Aterminal{
    using Adistinct_formula::Adistinct_formula;
    node_type type() const override{ return node_type::dF;}
};

class Anon_terminal: public Anode{
  public:
    vvu_pA possibilities;
    Anon_terminal(const string& name = "", const vvu_pA& possibilities = {});
};
// class Arepitition;
// using u_pA_r = unique_ptr<Arepitition>;
// using puiu_pA_r = pair<ui, u_pA_r>;
// using vpuiu_pA_r = vector<puiu_pA_r>;
class Arepitition: public Anon_terminal{
  public:
    vui spaces;
    Arepitition(const vui& spaces, const string& name = "", const vvu_pA& possibilities = {});
    node_type type() const override{ return node_type::R;}
};
class Acommon: public Anon_terminal{
  public:
    bool is_short;
    Acommon(const string& name = "", const bool& is_short = true, const vvu_pA& possibilities = {});
    // virtual ~Acommon() = 0;
};
class Aterm: public Acommon{
    using Aterm::Aterm;
    node_type type() const override{ return node_type::T;}
};
class Aformula: public Acommon{
    using Aformula::Aformula;
    node_type type() const override{ return node_type::F;}
};

Anode* parser(const vS& input, const string& start_symbol);// Earley algorithm with Aycock Horspool approach

class node{
  public:
    string name;
    node(const string& name);
    // virtual ~node() = 0;
    virtual node_type type() const = 0;
};
using u_pN = unique_ptr<node>;
using vu_pN = vector<u_pN>;

class terminal: public node{
  public:
    ui space;
    terminal(const ui& space = 0, const string& name = "");
};
class constant: public terminal{
    using terminal::terminal;
    node_type type() const override{ return node_type::C;}
};
class variable: public terminal{
    using variable::variable;
    node_type type() const override{ return node_type::V;}
};
class identifier: public terminal{
    using identifier::identifier;
    node_type type() const override{ return node_type::id;}
};
class propositional_variable: public terminal{
    using propositional_variable::propositional_variable;
    node_type type() const override{ return node_type::PV;}
};
class propositional_formula: public terminal{
    using propositional_formula::propositional_formula;
    node_type type() const override{ return node_type::PF;}
};
class regular_variable: public terminal{
    using regular_variable::regular_variable;
    node_type type() const override{ return node_type::rV;}
};
class distinct_variable: public terminal{
    using distinct_variable::distinct_variable;
    node_type type() const override{ return node_type::dV;}
};
class regular_term: public terminal{
    using regular_term::regular_term;
    node_type type() const override{ return node_type::rT;}
};
class distinct_term: public terminal{
    using distinct_term::distinct_term;
    node_type type() const override{ return node_type::dT;}
};
class regular_non_variable: public terminal{
    using regular_non_variable::regular_non_variable;
    node_type type() const override{ return node_type::rU;}
};
class distinct_non_variable: public terminal{
    using distinct_non_variable::distinct_non_variable;
    node_type type() const override{ return node_type::dU;}
};
class regular_formula: public terminal{
    using regular_formula::regular_formula;
    node_type type() const override{ return node_type::rF;}
};
class distinct_formula: public terminal{
    using distinct_formula::distinct_formula;
    node_type type() const override{ return node_type::dF;}
};

class non_terminal: public node{
  public:
    vu_pN definition;
    non_terminal(const string& name = "", const vu_pN& definition = {});
};
class repitition: public non_terminal{
  public:
    ui space;
    repitition(const ui& space = 0, const string& name = "", const vu_pN& definition = {});
    node_type type() const override{ return node_type::R;}
};
class common: public non_terminal{
  public:
    bool is_short;
    common(const bool& is_short = true, const string& name = "", const vu_pN& definition = {});
};
class term: public common{
    using term::term;
    node_type type() const override{ return node_type::T;}
};
class formula: public common{
    using formula::formula;
    node_type type() const override{ return node_type::F;}
};