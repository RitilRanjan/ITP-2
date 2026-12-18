#include "parser.h"

Anode::Anode(const string& name = ""): name(name){}
Aterminal::Aterminal(const terminal_type& ttype, const ui& space = 0, const string& name = ""):
    Anode(name), ttype(ttype), space(space){}
Anon_terminal::Anon_terminal(const non_terminal_type& ntype, const string& name = "", const vvu_pA& possibilities = {}):
    Anode(name), ntype(ntype), possibilities(possibilities){}

Anode* parser(const vS& input, const string& start_symbol){
    using enum node_type;
    using enum terminal_type;
    using enum non_terminal_type;
    Anode* answer;
    if(start_symbol == "_T") answer = new Anon_terminal(T);
    else if(start_symbol == "_F") answer = new Anon_terminal(F);
    else if(start_symbol == "_PF") answer = new Aterminal(PF);
    else{
        cerr << "wrong start symbol " << start_symbol;
        abort();
    }

    return answer;
}

void SPPF_to_tokens_helper(Anode* input, vS& answer){
    using enum node_type;
    if(input->type() == t) answer.emplace_back(new symbol(input->name, d_cAt_(input)->space));
    else{
        if(d_cAn_(input)->possibilities.empty()){
            cerr << "no node can have empty possibilities";
            abort();
        }
        for(auto& n1:d_cAn_(input)->possibilities[0]) SPPF_to_tokens_helper(n1.get(), answer);
    }
}
vS SPPF_to_tokens(Anode* input){
    vS answer;
    SPPF_to_tokens_helper(input, answer);
    return answer;   
}
void SPPF_verifier(Anode* input){
    using enum node_type;
    // using enum tokens;
    using enum terminal_type;
    if(!input){
        cerr << "nullptr input";
        abort();
    }
    auto its = symbol_table.find(input->name);
    if(its == symbol_table.end()){
        cerr << "unnamed symbol " << input->name;
        abort();
    }
    if(input->type() == t){
        auto n1 = d_cAt_(input);
        switch(its->second){
            case tokens::C: if(n1->ttype != C) break;
            case tokens::dF:  if(n1->ttype != dF) break;
            case tokens::V: if(n1->ttype != V) break;
        }
    }
}

node::node(const string& name = ""): name(name){}
terminal::terminal(const terminal_type& ttype, const ui& space = 0, const string& name = ""):
    node(name), ttype(ttype), space(space){}
non_terminal::non_terminal(const non_terminal_type& ntype, const string& name = "", vu_pN&& definition = {}):
    node(name), ntype(ntype), definition(std::move(definition)){}

vs tokens_to_rules(const vu_pA& input){
    vs answer;
    for(auto& n1:input) answer.emplace_back(n1->name);
    return answer;
}
node* ambiguity_resolver(Anode* input){
    using enum node_type;
    using enum non_terminal_type;
    if(!input) return nullptr;
    node* answer;
    if(input->type() == t) return new terminal(d_cAt_(input)->ttype, d_cAt_(input)->space, input->name);

    Anon_terminal* n1 = d_cAn_(input);
    if(n1->ntype == R){
        if(n1->possibilities.size() != 1){
            cerr << "There must be exactly 1 possibility for non-terminal repitition placeholder";
            abort();
        }
        auto itn = Production_Rules.find(n1->name);
        if(itn == Production_Rules.end() || itn->second.empty()){
            cerr << "No production rule found for repitition placeholder " << n1->name;
            abort();
        }
        auto itn2 = itn->second.find(tokens_to_rules(n1->possibilities[0]));
        if(itn2 == itn->second.end()){
            cerr << "Production rule ";
            for(auto& str:tokens_to_rules(n1->possibilities[0])) cout << str << " ";
            cout << endl << "does not exist for non-terminal repitition placeholder " << n1->name;
        }
        if(itn2->second < 0) return new non_terminal(R, n1->name, {});
        vu_pN definition;
        for(auto& n2:n1->possibilities[0]) definition.emplace_back(ambiguity_resolver(n2.get()));
        return new non_terminal(R, n1->name, std::move(definition));
    }

    if(n1->possibilities.size() > 2){
        cerr << "repitition placeholder cant have more than 2 derivations";
        abort();
    }
    if(n1->possibilities.empty()){
        cerr << "repitition placeholder must have atleast 1 derivation";
        abort();
    }
    // if(n1->spaces.size() != n1->possibilities.size()){
    //     cerr << "repitition placeholder must have same size of spaces as the number of possibilities";
    //     abort();
    // }
    if(n1->possibilities.size() == 2){
        if(n1->possibilities[0].empty() && n1->possibilities[1].empty()){
            cerr << "both derivations of repitition placeholder cant be empty";
            abort();
        }
        if(!n1->possibilities[0].empty() && !n1->possibilities[1].empty()){
            cerr << "both derivations of repitition placeholder cant be non-empty";
            abort();
        }
    }
    const vu_pA& definition = n1->possibilities.size()==1 ? n1->possibilities[0] :
        n1->possibilities[0].empty() ? n1->possibilities[1] : n1->possibilities[0];
    if(definition.empty()) return new repitition(n1->spaces[0], n1->name);
    
    if(definition.back()->type() != R ||
        definition.back()->name != n1->name){
        cerr << "last symbol in definition of repitition placeholder must be itself";
        abort();
    }
    vu_pN children;
    for(auto& n2:definition) children.emplace_back(ambiguity_resolver(n2.get()));
    return new repitition(n1->spaces[0], n1->name, std::move(children));

    return nullptr;
}