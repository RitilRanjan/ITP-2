#include "lexer.h"
#define print_enum(x) magic_enum::enum_name(x)
using vvs = vector<vs>;
using puiui = pair<ui, ui>;
using qpuiui = queue<puiui>;
using vvui = vector<vui>;
using vvvui = vector<vvui>;
using vvvvui = vector<vvvui>;
using vpuiui = vector<puiui>;
using vvpuiui = vector<vpuiui>;
using vvvpuiui = vector<vvpuiui>;

template <typename T>
string enum_to_string(const T& obj){
    ostringstream oss;
    oss << print_enum(obj);
    return oss.str();
}

struct Up_helper{// Serves 2 distinct purposes
    ui prev_i, prev_k, up_k;// up_j = prev_i
    Up_helper(const ui& prev_i, const ui& prev_k, const ui& up_k): prev_i(prev_i), prev_k(prev_k), up_k(up_k){}
    bool operator==(const Up_helper& other) const{
        return prev_i == other.prev_i && prev_k == other.prev_k && up_k == other.up_k; 
    }
    Up_helper(){}
};
namespace std{
    template <>
    struct hash<Up_helper>{
        size_t operator()(const Up_helper& obj) const noexcept {
            size_t h1 = hash<int>{}(obj.prev_i);
            size_t h2 = hash<int>{}(obj.prev_k);
            size_t h3 = hash<int>{}(obj.up_k);
            
            // Standard shift and bitwise combination formula
            h1 =  h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
            return h1 =  h1 ^ (h3 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
        }
    };
}
using vU = vector<Up_helper>;
using vvU = vector<vU>;
using vvvU = vector<vvU>;
using vvvvU = vector<vvvU>;
using u_sU = unordered_set<Up_helper>;
using u_mUui = unordered_map<Up_helper, ui>;
using u_mUU = unordered_map<Up_helper, Up_helper>;

class Earley_tuple{// LHS, production rule, dot position
  public:
    string LHS;
    sR_Tc_i Rule;
    ui pos;
    inline Earley_tuple(const string LHS, const sR_Tc_i& Rule, const ui& pos = 0):
        LHS(LHS), Rule(Rule), pos(pos){
        if(Rule->RHS.size() < pos){
            cerr << "Rule length = " << Rule->RHS.size() << " is less than pos = " << pos;
            abort();
        }
        for(auto& ptr:Rule->RHS){
            if(!ptr){
                cerr << "RHS contains nullptr";
                abort();
            }
        }
    }
    friend ostream& operator<<(ostream& os, const Earley_tuple& obj);
    rule_symbol* next() const;
    inline Earley_tuple(const Earley_tuple& other): LHS(other.LHS), Rule(other.Rule), pos(other.pos){}
    bool operator==(const Earley_tuple& other) const{ return LHS == other.LHS && Rule == other.Rule && pos == other.pos;}
};
using vE = vector<Earley_tuple>;
using vvE = vector<vE>;
using vvvE = vector<vvE>;
using puiE = pair<ui, Earley_tuple>;
using vpuiE = vector<puiE>;

/*
class Abase{ public: virtual ~Abase() = 0;};
inline Abase::~Abase(){}

class Anode: public Abase{
  protected:
    // virtual bool comparison_helper(const Anode& other) const{ return name() < other.name();}
  public:
    u_msTc_i it;
    ui pos;
    Anode(const ui& pos = 0, const u_msTc_i& it = symbol_table.end());
    string name() const;
    virtual node_type type() const = 0;
    tokens sub_type() const;
    friend ostream& operator<<(ostream& os, const Anode& obj){
        os << obj.name() << " (" << obj.pos << ")";
        return os;
    }
    // virtual ui size() const = 0;
    // inline friend bool operator<(const Anode& first, const Anode& second){ return first.comparison_helper(second);}
};
using s_pA = shared_ptr<Anode>;
// using vs_pA = vector<s_pA>;
using u_mUs_pA = unordered_map<Up_helper, s_pA>;

class Packed: public Abase{
  public:
    s_pA actual_node;
    Packed(const s_pA& acutal_node);
};
using u_pP = unique_ptr<Packed>;

class Aterminal: public Anode{// For terminals, their name can be present in both strings and production rules.
  public:
    ui space;
    u_pP prev;
    Aterminal(const ui& pos = 0, const u_msTc_i& it = symbol_table.end(), const ui& space = 0, u_pP&& prev = {});
    node_type type() const override;
    // ui size() const override;
};
#define d_cAt_ dynamic_cast<Aterminal*>

// using s_pAt = shared_ptr<Aterminal>;
// using vs_pAt = vector<s_pAt>;
// using s_pAn = shared_ptr<Anon_terminal>;
struct intermediate{
    vR_Tc_i itr;
    u_pP child;
    u_pP prev;
    intermediate(const vR_Tc_i& itr, u_pP&& child = {}, u_pP&& prev = {});
};
using u_pI = unique_ptr<intermediate>;
using vu_pI = vector<u_pI>;

class Anon_terminal: public Anode{// For repitition placeholder, its name can be present in production rules,
    // bool comparison_helper(const Anode& other) const override;
    public:// but not in strings. For long terms and formulae, their name will neither be present in production
    vu_pI possibilities;// rules nor strings. For short terms and formulae, their names can be present in both.
    Anon_terminal(const ui& pos = 0, const u_msTc_i& it = symbol_table.end(), vu_pI&& possibilities = {});
    node_type type() const override;
    // ui size() const override;
};
#define d_ccAn_ dynamic_cast<const Anon_terminal*>
#define d_cAn_ dynamic_cast<Anon_terminal*>
*/

class node{// AST
  public:
    inline virtual msTc_i iterator() const = 0;
    inline virtual string name() const{ return iterator()->first;};
    inline virtual node_type type() const = 0;
    inline virtual tokens sub_type() const{ return iterator()->second;};
    friend ostream& operator<<(ostream& os, const node& obj);
    inline virtual ui size() const = 0;
    inline virtual operator string() const = 0;
};
using u_pN = unique_ptr<node>;
class terminal: public node{// Warning: Repitition placeholder can be present in both terminal and non-terminal
  public:
    msTc_i its;
    ui space;
    terminal(const msTc_i& it = symbol_table.end(), const ui& space = 0);
    inline msTc_i iterator() const override{ return its;}
    inline node_type type() const override{ return node_type::t;}
    inline ui size() const override{ return 1;}
    inline operator string() const override{ return name();}
};
class non_terminal: public node{
  public:
    class linked_list;
    using u_pL = unique_ptr<linked_list>;
    sR_Tc_i itr;
    u_pL definition;// Empty only for null production rule of repitition placeholder
    non_terminal(const sR_Tc_i& itr = Production_Rules.begin()->second.end(), u_pL&& definition = {});
    inline msTc_i iterator() const override{ return itr->symbol_it;}
    string signature() const;
    inline node_type type() const override{ return node_type::n;}
    inline ui size() const override{
        if(definition) return definition->size();
        return 0;
    }
    vu_pR generate_rule() const;
    inline sR_Tc_i find_rule() const{ return ::find_rule(enum_to_string(sub_type()), std::move(generate_rule()));}
    inline operator string() const override{ return enum_to_string(sub_type());}
};
class pre_defined: public non_terminal{
  public:
    using enum tokens;
    using non_terminal::non_terminal;
    inline string name() const override{ return Predefined_Rules[signature()].first;}
    inline tokens sub_type() const override{
        string _name = name();
        if(_name == "T") return LT;
        if(_name == "F") return LF;
        if(_name != "PF"){
            cerr << "unidentified pre_defined node sub_type " << _name;
            abort();
        }
        return PF;
    }

};
using u_pL = non_terminal::u_pL;
class non_terminal::linked_list{
  public:
    u_pN val;// must not be empty
    u_pL next;// If empty, denotes end of production rule
    inline linked_list(u_pN&& val, u_pL&& next): val(std::move(val)), next(std::move(next)){}
    ui size() const;
    non_terminal::linked_list* end();
};


#define d_ct_ dynamic_cast<terminal*>
#define d_cn_ dynamic_cast<non_terminal*>
// using vN_ = vector<node*>;
// vs tokens_to_rules(const vs_pA& input);
// node* ambiguity_resolver(Anode* input);
void verify_list(const u_pL& input);
void verify_node(node* input);

bool search_earley(vE& S_i_j, const Earley_tuple& Et);// searches for a particular earley tuple(equality comparison)
bool search_earley(vE& S_i_j, const string& LHS, const sR_Tc_i& Rule, const ui& pos = 0);
void Predict(const string& LHS, vE& S_i_i, qpuiui& next, const ui& i);
void Scan(const Earley_tuple& Et, vE& S_i_plus_1_j, qpuiui& next, const ui& j, vui& Prev_i_plus_1_j, const ui& k);
vpuiE Completion_helper(const string& LHS, const vvE& S_j, vvvU& Up_i, const vvE& S_i, const ui& j, const ui& k);
void Complete(const Earley_tuple& Et, vvE& S_i, const vvE& S_j, qpuiui& next, vvvU& Up_i, const ui& j, const ui& k);
vvvE Earley_algorithm(const vS& input, const string& start_symbol, vvvvU& Up, vvvui& Prev, vvvvui& Nullable);
u_pL reverse_list(u_pL curr);// Simple linked list reversal
u_pL create_list(ui step, const ui& origin, ui index, const ui& N,
    const vvvE& S, const vS& input, const u_mUU& Up, const vvvui& Prev);
node* create_node(const ui& step, const ui& origin, const ui& index, const vvvE& S,
    const vS& input, const vvvvU& Up, const vvvui& Prev, const u_mUui& Nullable);
node* parser(const vS& input, const string& start_symbol);// Earley algorithm with Aycock Horspool approach, constructing AST
// void PPF_to_tokens_helper(Anode* input, vS& answer);
// vS PPF_to_tokens(Anode* input);
// void PPF_verifier(Anode* input);

