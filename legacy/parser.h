#include "AST_manipulation.h"
// using vvs = vector<vs>;
using pu_mS_ID_n_n_ = pair<u_mS_ID_n_, node*>;
using ps_ts_t = pair<size_t, size_t>;
using qps_ts_t = queue<ps_ts_t>;
using vvs_t = vector<vs_t>;
using vvvs_t = vector<vvs_t>;
using vvvvs_t = vector<vvvs_t>;
// using vps_ts_t = vector<ps_ts_t>;
// using vvps_ts_t = vector<vps_ts_t>;
// using vvvps_ts_t = vector<vvps_ts_t>;

struct Up_helper{// Serves 2 distinct purposes
    size_t prev_i, prev_k, up_k;// up_j = prev_i
    Up_helper(const size_t& prev_i, const size_t& prev_k, const size_t& up_k): prev_i(prev_i), prev_k(prev_k), up_k(up_k){}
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
using u_mUs_t = unordered_map<Up_helper, size_t>;
using u_mUU = unordered_map<Up_helper, Up_helper>;

class Earley_tuple{// LHS, production rule, dot position
  public:
    // Symbol_ID LHS;
    Rule_ID Rule_number;
    size_t pos;
    inline Production_Rule& rule() const{ return rule_table[Rule_number];}
    inline Symbol_ID& LHS() const{ return rule().LHS;}
    inline vS_ID& RHS() const{ return rule().RHS;}
    inline float& priority() const{ return rule().priority;}
    inline Symbol_ID& owner_symbol() const{ return rule().owner_symbol;}

    inline Earley_tuple(const Rule_ID& Rule_number, const size_t& pos = 0): Rule_number(Rule_number), pos(pos){
        if(RHS().size() < pos){
            cerr << "Rule length = " << RHS().size() << " is less than pos = " << pos;
            abort();
        }
        // for(auto& ptr:RHS()){
        //     if(!ptr){
        //         cerr << "RHS contains nullptr";
        //         abort();
        //     }
        // }
    }
    // friend ostream& operator<<(ostream& os, const Earley_tuple& obj);
    inline Symbol_ID prev() const{
        if(!pos) return INVALID;
        return RHS()[pos - 1];
    }
    inline Symbol_ID next() const{
        if(pos == RHS().size()) return INVALID;
        return RHS()[pos];
    }
    inline Earley_tuple(const Earley_tuple& other): Rule_number(other.Rule_number), pos(other.pos){}
    inline bool operator==(const Earley_tuple& other) const{ return Rule_number == other.Rule_number && pos == other.pos;}
};
using vE = vector<Earley_tuple>;
using vvE = vector<vE>;
using vvvE = vector<vvE>;
using ps_tE = pair<size_t, Earley_tuple>;
using vps_tE = vector<ps_tE>;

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

// using vN_ = vector<node*>;
// vs tokens_to_rules(const vs_pA& input);
// node* ambiguity_resolver(Anode* input);

// void verify_list(const u_pL& input); UNCOMMENT THIS DURING DEBUGGING
// void verify_node(node* input);

bool search_earley(vE& S_i_j, const Earley_tuple& Et);// searches for a particular earley tuple(equality comparison)
bool search_earley(const vE& S_i_j, const Rule_ID& Rule_number, const size_t& pos = 0);
void Predict(const Symbol_ID& LHS, vE& S_i_i, qps_ts_t& curr, const size_t& i);
void Scan(const Earley_tuple& Et, vE& S_i_plus_1_j, qps_ts_t& next, const size_t& j, vs_t& Prev_i_plus_1_j, const size_t& k);
vps_tE Completion_helper(const Symbol_ID& LHS, const vvvE& S, u_mUU& Up, const size_t& i, const size_t& j, const size_t& k, const size_t& N);
void Complete(const Earley_tuple& Et, vvvE& S, qps_ts_t& curr, u_mUU& Up, const size_t& i, const size_t& j, const size_t& k, const size_t& N);
void Aycock(const Earley_tuple& Et, vvvE& S, qps_ts_t& curr, const size_t& i, const size_t& j, const size_t& k, const size_t& N, u_mUU& Up);
vvvE Earley_algorithm(const size_t& N, const vT& input, const Symbol_ID& start_symbol, u_mUU& Up, vvvs_t& Prev);
u_pL reverse_list(u_pL curr);// Simple linked list reversal
u_pL create_list(size_t step, const size_t& origin, size_t index, const size_t& N,
    const vvvE& S, const vT& input, const u_mUU& Up, const vvvs_t& Prev);
node* create_node(const size_t& step, const size_t& origin, const size_t& index, const size_t& N,
    const vvvE& S, const vT& input, const u_mUU& Up, const vvvs_t& Prev);
node* parser(const vT& input, const Symbol_ID& start_symbol);// Earley algorithm with Aycock Horspool approach, constructing AST
// void PPF_to_tokens_helper(Anode* input, vT& answer);
// vT PPF_to_tokens(Anode* input);
// void PPF_verifier(Anode* input);

