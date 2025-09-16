#include <lean/lean.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct env {
    void* x1;
    void* x2;
    void* x3;
    void* x4;
    void* x5;
} env;

typedef struct str_array {
    const char** ptr;
    size_t       len;
} str_array;

str_array str_array_from_lean_obj(lean_obj_arg strs) {
    lean_object** strs_c_ptr = lean_array_cptr(strs);
    size_t strs_count = lean_array_size(strs);
    const char** c_strs = malloc(strs_count * sizeof(const char*));
    for (int idx = 0; idx < strs_count; idx++) {
        c_strs[idx] = lean_string_cstr(strs_c_ptr[idx]);
    }
    return (str_array) { .ptr = c_strs, .len = strs_count };
}

typedef void* egraph;

extern void free_egraph(egraph);

void egraph_finalize(egraph obj) {
    free_egraph(obj);
}

void egraph_foreach(egraph _x, b_lean_obj_arg _y) {
    // do nothing since `egraph` does not contain nested Lean objects
}

static lean_external_class* egraph_class = NULL;

lean_object* egraph_to_lean(egraph e) {
    if (egraph_class == NULL) {
        egraph_class = lean_register_external_class(egraph_finalize, egraph_foreach);
    }
    return lean_alloc_external(egraph_class, e);
}

egraph to_egraph(b_lean_obj_arg e) {
    return (egraph)(lean_get_external_data(e));
}

typedef struct egg_result {
    uint8_t success;
    char* info;
    egraph graph;
} egg_result;

lean_obj_res egg_result_to_lean(egg_result result) {
    lean_object* info  = lean_mk_string(result.info);
    lean_object* graph = egraph_to_lean(result.graph);

    lean_object* lean_result = lean_alloc_ctor(0, 2, sizeof(uint8_t));
    lean_ctor_set(lean_result, 0, info);
    
    unsigned scalar_base_offset = lean_ctor_num_objs(lean_result) * sizeof(void*);
    lean_ctor_set_uint8(lean_result, scalar_base_offset + 0, result.success);

    if (graph == NULL) {
        lean_object* option_nil = lean_alloc_ctor(0, 0, 0); // Option.nil
        lean_ctor_set(lean_result, 1, option_nil);
    } else {
        lean_object* some_graph = lean_alloc_ctor(1, 1, 0); // Option.some
        lean_ctor_set(some_graph, 0, graph);
        lean_ctor_set(lean_result, 1, some_graph);
    }

    return lean_result;
}

extern egg_result run_egg(uint8_t flag, str_array input, void* e);

lean_obj_res run_egg_c(uint8_t flag, lean_obj_arg i, lean_obj_arg x1, lean_obj_arg x2, lean_obj_arg x3, lean_obj_arg x4, lean_obj_arg x5) {
    env e = { .x1 = x1, .x2 = x2, .x3 = x3, .x4 = x4, .x5 = x5 };
    str_array input = str_array_from_lean_obj(i);
    
    egg_result res = run_egg(flag, input, &e);
    
    lean_obj_res result = egg_result_to_lean(res);
    lean_object* metam_state = lean_alloc_ctor(0, 2, 0);
    lean_ctor_set(metam_state, 0, result);
    lean_ctor_set(metam_state, 1, x5);

    // TODO: Is it safe to free this?
    free(input.ptr);

    return metam_state;
}

extern egg_result query_egraph(egraph graph, const char* query);

lean_obj_res query_egraph_c(b_lean_obj_arg g, lean_obj_arg q) {
    const char* query = lean_string_cstr(q);
    egraph graph = to_egraph(g);
    egg_result result = query_egraph(graph, query);
    return egg_result_to_lean(result);    
}