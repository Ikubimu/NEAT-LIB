#include "../inc/NEAT-LIB.hpp"

#define PROB_NEW_NODE 30000 // sobre 1000000, un 3%
#define MAX_WEIGHT 5.0      // los pesos se mueven en [-MAX_WEIGHT, MAX_WEIGHT]

neat::neat(uint32_t num_population, uint32_t num_inputs, uint32_t num_outputs)
:
num_population(num_population),
num_outputs(num_outputs),
num_inputs(num_inputs),
spc(num_population, num_outputs, num_inputs, 6)
{
    node_counter = num_outputs + num_inputs;
    pointer = nullptr;
    for(uint32_t i=0; i<num_population; i++)
    {
        population.push_back(genome(num_inputs, num_outputs, i));
    }

    link_counter = 0;
    for(uint32_t i=0; i<num_inputs; i++)
    {
        id_inputs.push_back(num_outputs+i);
        std::string in = std::to_string(num_outputs+i); 
        for(uint32_t j=0; j<num_outputs; j++)
        {
            std::string out = std::to_string(j);
            std::string key = out + "-" + in;
            innovation_map.insert({key, link_counter});
            link_counter++;
        }
    }
}


bool neat::set_genome(uint32_t genome_id)
{
    if(genome_id >= population.size()) return false;

    pointer = &population[genome_id];
    return true;
    
}
bool neat::predict_train(std::vector<double> inputs, std::vector<double> *outputs)
{
    if(pointer == nullptr)
    {
        std::cout<<"pointer_error";
        return false;
    }

    if(inputs.size() != num_inputs)
    {
        std::cout<<"input_error";
        return false;
    }

    pointer->reset_all();

    for(uint32_t i=0; i<num_inputs; i++)
    {
        pointer->set_input(id_inputs[i], inputs[i]);
    }
    pointer->step_forward(outputs);

    return true;
}

bool neat::predict(std::vector<double> inputs, std::vector<double> *outputs)
{
    if(winner == nullptr)
    {
        std::cout<<"pointer_error";
        return false;
    }

    if(inputs.size() != num_inputs)
    {
        std::cout<<"input_error";
        return false;
    }

    winner->reset_all();

    for(uint32_t i=0; i<num_inputs; i++)
    {
        winner->set_input(id_inputs[i], inputs[i]);
    }
    winner->step_forward(outputs);

    return true;
}

void neat::mutate()
{
    genome* ptr;
    for(uint32_t i=0; i<num_population; i++)
    {
        ptr = &population[i];
        if(!ptr->elite) genome_mutation(ptr);
    }
}

void neat::genome_mutation(genome* target)
{
    uint32_t prob = rand_uint(1000000);
    if(prob<PROB_NEW_NODE) create_node(target);

    prob = rand_uint(1000000);
    if(prob<100000)add_rand_link(target);

    prob = rand_uint(1000000);
    if(prob<100000)add_rand_link(target);

    prob = rand_uint(1000000);
    if(prob<10000) toggle_link(target);

    prob = rand_uint(1000000);
    if(prob<500000) change_rand_weight(target);

    prob = rand_uint(1000000);
    if(prob<500000) change_rand_weight(target);

    prob = rand_uint(1000000);
    if(prob<500000) change_rand_weight(target);

    prob = rand_uint(1000000);
    if(prob<850000) change_regular_weight(target);

    prob = rand_uint(1000000);
    if(prob<850000) change_regular_weight(target);

    prob = rand_uint(1000000);
    if(prob<850000) change_regular_weight(target);

}

void neat::create_node(genome* target)
{
    uint32_t target_id = target->get_rand_id_link();
    link* target_link = target->get_link_by_id(target_id);

    double old_weight = target_link->weight;
    uint32_t link_node_in = target_link->node_in;
    uint32_t link_node_out = target_link->node_out;

    node* node_in = target->get_node_by_id(link_node_in);
    node* node_out = target->get_node_by_id(link_node_out);
    uint32_t layer = node_in->layer;
    target->new_node(node_counter, (uint32_t)(layer+1));
    if(layer+1 == node_out->layer) target->propagate_layer(layer+1);
    target->add_layer_id(layer+1, node_counter);
    // entrada con peso 1 y salida con el peso antiguo, asi la red apenas cambia al crecer
    uint32_t link_out = link_counter;
    add_link(target, node_counter, link_node_out);
    target->get_link_by_id(link_out)->weight = old_weight;
    uint32_t link_in = link_counter;
    add_link(target, link_node_in, node_counter);
    target->get_link_by_id(link_in)->weight = 1.0;

    target->delete_link(target_id);
    node_counter++;
}

void neat::add_link(genome* target, uint32_t id_node_a, uint32_t id_node_b)
{
    target->new_link(id_node_a, id_node_b, link_counter);
    add_key_link(id_node_a, id_node_b);
    link_counter++;
}

void neat::add_rand_link(genome* target)
{
    uint32_t num = target->get_num_hidden();
    if(num == 0) return;

    for(uint8_t i=0; i<100; i++)
    {
        uint32_t id_a = target->get_rand_id_node();
        uint32_t id_b = target->get_rand_id_node();
        node* a = target->get_node_by_id(id_a);
        node* b = target->get_node_by_id(id_b);
        
        if((id_a == id_b) || ((a->type == b->type) && (a->type != node::HIDDEN))) continue;
        
        if(check_key_link(id_a, id_b) || (a->layer == b->layer)) continue;

        if(a->layer > b->layer)
        {
            add_link(target, id_b, id_a);
        }
        else
        {
            add_link(target, id_a, id_b);
        }
        break;
    }
}

void neat::add_key_link(uint32_t id_a, uint32_t id_b)
{
    if(id_a > id_b)
    {
        uint32_t aux = id_a;
        id_a = id_b;
        id_b = aux;
    }
    std::string key = std::to_string(id_a) + "-" + std::to_string(id_b);
    innovation_map.insert({key, link_counter});
}

bool neat::check_key_link(uint32_t id_a, uint32_t id_b)
{
    if(id_a > id_b)
    {
        uint32_t aux = id_a;
        id_a = id_b;
        id_b = aux;
    }

    std::string key = std::to_string(id_a) + "-" + std::to_string(id_b);
    auto it = innovation_map.find(key);
    if(it != innovation_map.end())
    {
        return true;
    }

    return false;
}

void neat::toggle_link(genome* target)
{
    uint32_t target_id = target->get_rand_id_link();
    link* target_link = target->get_link_by_id(target_id);

    target_link->enable = !(target_link->enable);
}

void neat::change_rand_weight(genome* target)
{
    uint32_t target_id = target->get_rand_id_link();
    link* target_link = target->get_link_by_id(target_id);

    target_link->weight = rand_double(-MAX_WEIGHT, MAX_WEIGHT);
}

void neat::change_regular_weight(genome* target)
{
    uint32_t target_id = target->get_rand_id_link();
    link* target_link = target->get_link_by_id(target_id);

    double value = rand_double(-0.5, 0.5);
    double weight = target_link->weight + value;

    if(weight < -MAX_WEIGHT || weight > MAX_WEIGHT)
    {
        weight += (-2.0)*value;
    }

    target_link->weight = weight;
}

void neat::configure_species()
{
    spc.set_species(&population);
    std::cout<<"set"<<std::endl;
    #if 0
    for(uint32_t i=0; i<spc.species.size(); i++)
    {
        std::cout<<(int)i<<": "<<spc.species[i].members.size()<<std::endl;
    }
    #endif
    spc.set_adj_fitness();
    for(uint32_t i=0; i<spc.species.size(); i++)
    {
        std::cout<<(int)spc.species[i].members.size()<<" "<<(int)spc.species[i].offspring<<std::endl;
    }
    std::cout<<"fit"<<std::endl;
    std::vector<genome> new_population;
    std::cout<<"np"<<std::endl;
    spc.set_new_population(&new_population);
    std::cout<<"size: "<<new_population.size()<<std::endl;
    population = new_population;
    
}

void neat::train_fitness(double fitness)
{
    pointer->set_fitness(fitness);
    if(round(fitness) == 4.0)
    {
        winner = std::make_unique<genome>(pointer, 1);
    }
}

uint32_t neat::get_num_nodes()
{
    return pointer == nullptr ? 0 : pointer->get_num_nodes();
}

uint32_t neat::get_depth()
{
    return pointer == nullptr ? 0 : pointer->get_depth();
}

void neat::test_crosover()
{
    uint32_t id_1 = rand_uint(num_population);
    uint32_t id_2;
    do
    {
        id_2 = rand_uint(num_population);
    } while (id_1 == id_2);

    genome *p1 = &population[id_1];
    genome *p2 = &population[id_2];

    genome s1 = cross_genome(p1, p2, 10);

    p1->show_genome_path();
    p2->show_genome_path();
    s1.show_genome_path();
}