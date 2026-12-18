#include "parser.h"

Anode::Anode(const string& name = ""): name(name){}
Aterminal::Aterminal(const ui& space, const string& name = ""): Anode(name), space(space){}
Anon_terminal::Anon_terminal(const string& name = "", const vvu_pA& possibilities = {}):
    Anode(name), possibilities(possibilities){}
Acommon::Acommon(const string& name = "", const bool& is_short = true, const vvu_pA& possibilites = {}):
    Anon_terminal(name, possibilities), is_short(is_short){}
Arepitition::Arepitition(const vui& spaces, const string& name = "", const vvu_pA& possibilities = {}):
    Anon_terminal(name, possibilities), spaces(spaces){}

Anode* parser(const vS& input, const string& start_symbol){
    Anode* answer;
    if(start_symbol == "_T") answer = new Aterm();
    else if(start_symbol == "_F") answer = new Aformula();
    else if(start_symbol == "_PF") answer = new Apropositional_formula();
    else{
        cerr << "wrong start symbol " << start_symbol;
        abort();
    }

    return answer;
}

node::node(const string& name = ""): name(name){}
terminal::terminal(const ui& space = 0, const string& name = ""): node(name), space(space){}
non_terminal::non_terminal(const string& name = "", const vu_pN& definition = {}):
    node(name), definition(definition){}
common::common(const bool& is_short = true, const string& name = "", const vu_pN& possibilites = {}):
    non_terminal(name, definition), is_short(is_short){}
repitition::repitition(const ui& space = 0, const string& name = "", const vu_pN& definition = {}):
    non_terminal(name, definition), space(space){}

node* ambiguity_resolver(Anode* input){
    using enum node_type;
    if(!input) return nullptr;
    node* answer;

    switch(input->type()){
        case C: return new constant(input->space, input->name);
        case T: answer = new term();
        case F: answer = new formula();
        case PF: answer = new propositional_formula();
        default:{
            cerr << "wrong input node type";
            abort();
        }
    }

}