#include "lexer.h"
#define print(x) magic_enum::enum_name(x)
// enum class terminal_type{id, V, C, PV, PF, rV, rT, rU, rF, dV, dT, dU, dF, r};
// enum class non_terminal_type{T, F, R};
using vvs = vector<vs>;
using puiui = pair<ui, ui>;
using qpuiui = queue<puiui>;
using vvui = vector<vui>;
using vvvui = vector<vvui>;
using vvvvui = vector<vvvui>;
using vpuiui = vector<puiui>;
using vvpuiui = vector<vpuiui>;
using vvvpuiui = vector<vvpuiui>;

struct Up_helper{
    ui prev_i, prev_k, up_k;// up_j = prev_k
    Up_helper(const ui& prev_i, const ui& prev_k, const ui& up_k): prev_i(prev_i), prev_k(prev_k), up_k(up_k){}
};
using vU = vector<Up_helper>;
using vvU = vector<vU>;
using vvvU = vector<vvU>;
using vvvvU = vector<vvvU>;

class Earley_tuple{
  public:
    string LHS;
    // vu_pR RHS;
    vpvu_pRfc_i RHS;
    ui pos;
    // ui origin;
    inline Earley_tuple(const string LHS, const vpvu_pRfc_i& RHS, const ui& pos = 0):
        LHS(LHS), RHS(RHS), pos(pos){
        if(RHS->first.size() < pos){
            cerr << "Rule length = " << RHS->first.size() << " is less than pos = " << pos;
            abort();
        }
        for(auto& ptr:RHS->first){
            if(!ptr){
                cerr << "RHS contains nullptr";
                abort();
            }
        }
    }
    friend ostream& operator<<(ostream& os, const Earley_tuple& obj);
    rule_symbol* next() const;
    inline Earley_tuple(const Earley_tuple& other): LHS(other.LHS), RHS(other.RHS), pos(other.pos){}
    bool operator==(const Earley_tuple& other) const{ return LHS == other.LHS && RHS == other.RHS && pos == other.pos;}
};
using vE = vector<Earley_tuple>;
using vvE = vector<vE>;
using vvvE = vector<vvE>;
using puiE = pair<ui, Earley_tuple>;
using vpuiE = vector<puiE>;

class Packed;
using s_pP = shared_ptr<Packed>;
using vs_pP = vector<s_pP>;
class Anode{
  protected:
    virtual bool comparison_helper(const Anode& other) const{ return name() < other.name();}
  public:
    u_msTc_i it;
    Anode(const u_msTc_i& it = symbol_table.end());
    string name() const;
    virtual node_type type() const = 0;
    tokens sub_type() const;
    friend ostream& operator<<(ostream& os, const Anode& obj){
        os << obj.name() << " ";
        return os;
    }
    virtual ui size() const = 0;
    inline friend bool operator<(const Anode& first, const Anode& second){ return first.comparison_helper(second);}
};
using u_pA = unique_ptr<Anode>;
using vu_pA = vector<u_pA>;
using pvu_pAf = pair<vu_pA, float>;
using vpvu_pAf = vector<pvu_pAf>;
using vpvu_pAfc_i = vpvu_pAf::const_iterator;
using v_vpvu_pAfc_i = vector<vpvu_pAfc_i>;
class Aterminal: public Anode{// For terminals, their name can be present in both strings and production rules.
  public:
    ui space;
    Aterminal(const ui& space = 0, const u_msTc_i& it = symbol_table.end());
    node_type type() const override;
    ui size() const override;
};

#define d_ccAn_ dynamic_cast<const Anon_terminal*>
class Anon_terminal: public Anode{// For repitition placeholder, its name can be present in production rules,
    bool comparison_helper(const Anode& other) const override;
  public:// but not in strings. For long terms and formulae, their name will neither be present in production
    vpvu_pAf possibilities;// rules nor strings. For short terms and formulae, their names can be present in both.
    Anon_terminal(const u_msTc_i& it = symbol_table.end(), const vpvu_pAf& possibilities = {});
    node_type type() const override;
    ui size() const override;
};

#define d_cAn_ dynamic_cast<Anon_terminal*>
#define d_cAt_ dynamic_cast<Aterminal*>
bool search_earley(vE& S_i_j, const Earley_tuple& Et);
bool search_earley(vE& S_i_j, const string& LHS, const vpvu_pRfc_i& RHS, const ui& pos = 0);
void Predict(const string& LHS, vE& S_i_i, qpuiui& next, const ui& i);
void Scan(const Earley_tuple& Et, vE& S_i_plus_1_j, qpuiui& next, const ui& j, vui& Prev_i_plus_1_j, const ui& k);
vpuiE Completion_helper(const string& LHS, const vvE& S_j, vvvU& Up_i, const vvE& S_i, const ui& j, const ui& k);
void Complete(const Earley_tuple& Et, vvE& S_i, const vvE& S_j, qpuiui& next, vvvU& Up_i, const ui& j, const ui& k);
vvvE Earley_algorithm(const vS& input, const string& start_symbol, vvvvU& Up, vvvui& Prev, vvvvui& Nullable);
Anode* parser(const vS& input, const string& start_symbol);// Earley algorithm with Aycock Horspool approach
void SPPF_to_tokens_helper(Anode* input, vS& answer);
vS SPPF_to_tokens(Anode* input);
void SPPF_verifier(Anode* input);

class node{
  public:
    u_msTc_i it;
    node(const u_msTc_i& it = symbol_table.end());
    string name() const;
    virtual node_type type() const = 0;
    tokens sub_type() const;
    friend ostream& operator<<(ostream& os, const node& obj){
        os << obj.name() << " ";
        return os;
    }
};
using u_pN = unique_ptr<node>;
using vu_pN = vector<u_pN>;
class terminal: public node{
  public:
    ui space;
    terminal(const ui& space = 0, const u_msTc_i& it = symbol_table.end());
    node_type type() const override{ return node_type::t;}
};
class non_terminal: public node{
  public:
    vu_pN definition;
    non_terminal(const u_msTc_i& it = symbol_table.end(), vu_pN&& definition = {});
    node_type type() const override{ return node_type::n;}
};

#define d_ct_ dynamic_cast<terminal*>
#define d_cn_ dynamic_cast<non_terminal*>
using vN_ = vector<node*>;
vs tokens_to_rules(const vu_pA& input);
node* ambiguity_resolver(Anode* input);
void AST_verifier(node* input);
