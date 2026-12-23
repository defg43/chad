// SPDX-License-Identifier: MIT
// Copyright (C) 2023-2025 defg43
// https://github.com/defg43/

#ifndef _CSTL_H_
#define _CSTL_H_

#define CSTL_alloc malloc
#define CSTL_realloc realloc
#define CSTL_dealloc free

#define dynarray(T) struct dynarray_##T {					\
	T *at;													\
	size_t count;											\
	size_t capacity;										\
}

#define create_dynarray(T) ({								\
	(dynarray(T)) {											\
		.at = NULL,											\
		.count = 0,											\
		.capacity = 0, 										\
	};														\
})

#define dynarray_get_count(array) (array.count)

#define dynarray_append(array, element) ({					\
	bool return_value = false;								\
	size_t element_byte_size = sizeof(array.at[0]);			\
	if(array.count >= array.capacity) {						\
		size_t new_capacity = 								\
			array.capacity == 0 ? 4 : 2 * array.capacity;	\
		void *realloc_result =								\
			CSTL_realloc(array.at, 							\
			new_capacity * element_byte_size);				\
		if(realloc_result) {								\
			array.at = realloc_result;						\
			array.capacity = new_capacity;					\
		} else if(array.capacity == 0) {					\
			fprintf(stderr, 								\
			"failed to allocate memory for dynamic array");	\
			exit(EXIT_FAILURE);								\
		}													\
	}														\
	if(array.count < array.capacity) {						\
		array.at[array.count] = element;					\
		array.count++;										\
		return_value = true;								\
	}														\
	return_value;											\
})

#define dynarray_insert(array, position, element)	({		\
	bool return_value = false;								\
	if (array.count < position) {							\
		return_value = false;								\
	} else if (array.count == position) {					\
		return_value = dynarray_append(array, element);		\
	} else if (dynarray_append(array, 						\
		array.at[array.count - 1])) { 						\
		memmove(array.at + position + 1, 					\
			array.at + position, 							\
			(array.count - position) 						\
			* sizeof(*array.at)); 							\
		array.at[position] = element;						\
		return_value = true;								\
	}														\
	return_value;											\
})

#define dynarray_remove(array, position)	({				\
	bool _hidden_return_value = false;						\
	if((position) >= (array).count) {						\
		_hidden_return_value = false;						\
	} else {												\
		memmove((array).at + (position),					\
			(array).at + (position) + 1,					\
			((array).count - (position) - 1) 				\
			* sizeof(*(array).at));							\
															\
		(array).count--;									\
		_hidden_return_value = true;						\
		if((array).capacity > 4 &&							\
			(array).count * 2 < (array).capacity) {			\
			void *_hidden_resize = CSTL_realloc((array).at, \
				(sizeof((array).at[0]) * (array).capacity) / 2);\
			if(_hidden_resize != NULL) {					\
				(array).at = _hidden_resize;				\
				(array).capacity /= 2;						\
			}												\
		}													\
	}														\
	_hidden_return_value;									\
})

#define destroy_dynarray(array) ({							\
	if (array.at) { 										\
    	CSTL_dealloc(array.at); 							\
	}														\
	array.at = NULL;										\
	array.count = 0;										\
	array.capacity = 0;										\
})

// returns the index of the first element for which predicate(element) is
// true, or -1 if no element matches
#define dynarray_find(array, predicate) ({					\
	long _hidden_found_index = -1;							\
	for(size_t _hidden_i = 0; _hidden_i < (array).count; _hidden_i++) { \
		if(predicate((array).at[_hidden_i])) {					\
			_hidden_found_index = (long)_hidden_i;				\
			break;												\
		}														\
	}															\
	_hidden_found_index;										\
})

// returns the index of the last element for which predicate(element) is
// true, or -1 if no element matches
#define dynarray_find_last(array, predicate) ({			\
	long _hidden_found_index = -1;							\
	for(size_t _hidden_i = (array).count; _hidden_i --> 0;) { \
		if(predicate((array).at[_hidden_i])) {					\
			_hidden_found_index = (long)_hidden_i;				\
			break;												\
		}														\
	}															\
	_hidden_found_index;										\
})

// true if predicate(element) holds for at least one element
#define dynarray_any(array, predicate) ({						\
	bool _hidden_any_found = false;								\
	for(size_t _hidden_i = 0; _hidden_i < (array).count; _hidden_i++) { \
		if(predicate((array).at[_hidden_i])) {						\
			_hidden_any_found = true;									\
			break;														\
		}																\
	}																	\
	_hidden_any_found;												\
})

// true if predicate(element) holds for every element (vacuously true for
// an empty array)
#define dynarray_all(array, predicate) ({						\
	bool _hidden_all_matched = true;								\
	for(size_t _hidden_i = 0; _hidden_i < (array).count; _hidden_i++) { \
		if(!predicate((array).at[_hidden_i])) {						\
			_hidden_all_matched = false;								\
			break;														\
		}																\
	}																	\
	_hidden_all_matched;												\
})

// reverses the array in place
#define dynarray_reverse(array) ({								\
	size_t _hidden_lo = 0;										\
	size_t _hidden_hi = (array).count ? (array).count - 1 : 0;	\
	while(_hidden_lo < _hidden_hi) {								\
		typeof((array).at[0]) _hidden_tmp = (array).at[_hidden_lo]; \
		(array).at[_hidden_lo] = (array).at[_hidden_hi];			\
		(array).at[_hidden_hi] = _hidden_tmp;						\
		_hidden_lo++;												\
		_hidden_hi--;												\
	}																\
})

// resets count to 0 but keeps the allocated buffer/capacity around for reuse.
// does NOT free or destroy the elements themselves -- if the elements own
// resources, destroy those first.
#define dynarray_clear(array) ({								\
	(array).count = 0;											\
})

// sorts the array in place using qsort. comparator has the usual qsort
// signature: int comparator(const void *a, const void *b)
#define dynarray_sort(array, comparator) ({					\
	if((array).count > 0) {									\
		qsort((array).at, (array).count, 						\
			sizeof((array).at[0]), comparator);					\
	}															\
})

// removes consecutive duplicate elements in place (like std::unique) --
// call dynarray_sort first if duplicates aren't already adjacent.
// equals has the signature: bool equals(typeof(array.at[0]) a, typeof(array.at[0]) b)
#define dynarray_dedup(array, equals) ({						\
	if((array).count > 1) {									\
		size_t _hidden_write = 1;								\
		for(size_t _hidden_read = 1; _hidden_read < (array).count; _hidden_read++) { \
			if(!equals((array).at[_hidden_write - 1], (array).at[_hidden_read])) { \
				(array).at[_hidden_write] = (array).at[_hidden_read];	\
				_hidden_write++;										\
			}														\
		}															\
		(array).count = _hidden_write;								\
	}															\
})

// returns a new dynarray containing copies of elements in [start, end)
#define dynarray_slice(array, start, end) ({					\
	typeof(array) _hidden_slice_result = { .at = NULL, .count = 0, .capacity = 0 }; \
	for(size_t _hidden_i = (start); _hidden_i < (end) && _hidden_i < (array).count; _hidden_i++) { \
		dynarray_append(_hidden_slice_result, (array).at[_hidden_i]);	\
	}															\
	_hidden_slice_result;										\
})

#define stack(T) struct stack_##T {							\
	T *at;													\
	size_t count;											\
	size_t capacity;										\
}
#define create_stack(T) ({               					\
    (stack(T)) {                         					\
        .at = NULL,                      					\
        .count = 0,                       					\
        .capacity = 0,                     					\
    };                                   					\
})

#define stack_get_count(stack) ((stack).count)

#define stack_push(stack, element) ({                       \
    bool return_value = false;                              \
    size_t element_byte_size = sizeof(stack.at[0]);         \
    if (stack.capacity == 0) {                              \
        void *alloc_result = 								\
        	CSTL_alloc(4 * element_byte_size);   			\
        if (alloc_result) {                                 \
            stack.at = alloc_result;                        \
            stack.capacity = 4;                             \
            return_value = true;                            \
        } else {                                            \
            fprintf(stderr, "Memory allocation failed\n");  \
            exit(EXIT_FAILURE);                             \
        }                                                   \
    }                                                       \
    if (stack.count >= stack.capacity) {                    \
        void *realloc_result = 								\
        	CSTL_realloc(stack.at, 							\
        		2 * stack.capacity * element_byte_size); 	\
        if (realloc_result) {                               \
            stack.at = realloc_result;                      \
            stack.capacity *= 2;                            \
        } else {                                            \
            return_value = false;                           \
        }                                                   \
    }                                                       \
    if (stack.count < stack.capacity) {                     \
        stack.at[stack.count] = element;                    \
        stack.count++;                                      \
        return_value = true;                                \
    }                                                       \
    return_value;                                           \
})

#define stack_pop(stack) ({                                 \
    struct {                                                \
    	typeof((stack).at[0]) value;                        \
    	bool valid;                                         \
    } _hidden_ret = { .valid = (stack).count > 0 };         \
    if (_hidden_ret.valid) {                                \
        (stack).count--;                                    \
        _hidden_ret.value = (stack).at[(stack).count];      \
        if ((stack).capacity > 4 &&                         \
        	(stack).count * 4 < (stack).capacity) {         \
            void *_hidden_resize = CSTL_realloc((stack).at, \
                (sizeof((stack).at[0]) * (stack).capacity) / 2);\
            if (_hidden_resize) {                           \
                (stack).at = _hidden_resize;                \
                (stack).capacity /= 2;                      \
            }                                               \
        }                                                   \
    }                                                       \
    _hidden_ret;                                            \
})

#define stack_top(stack) ({                                 \
    typeof(stack.at[0]) return_value;                       \
    if (stack.count == 0) {                                 \
        fprintf(stderr, "Error: Stack is empty\n");         \
        exit(EXIT_FAILURE);                                 \
    }                                                       \
    return_value = stack.at[stack.count - 1];               \
    return_value;                                           \
})

#define destroy_stack(stack) ({                             \
    if (stack.at) { CSTL_dealloc(stack.at); }               \
    stack.at = NULL;                                        \
    stack.count = 0;                                        \
    stack.capacity = 0;                                     \
})

#define hashtable(T1, T2) struct hashtable_##T1##_##T2 { 	\
	T1 *key;												\
	T2 *value;												\
	uint8_t *state;											\
	size_t count;											\
	size_t capacity;										\
}

#define create_hashtable(T1, T2) ({                      	\
    (hashtable(T1, T2)) {                                	\
        .key = NULL,                                     	\
        .value = NULL,                                   	\
        .state = NULL,                                   	\
        .count = 0,                                      	\
        .capacity = 0,                                   	\
    };                                                  	\
})

// this probably isnt the best hash function
#define hash_function(key, cap) ((size_t)(key) % (cap))

#define hashtable_expand(ht) ({                            	\
    size_t _hidden_new_cap = ((ht).capacity == 0) ?			\
    	4 : (ht).capacity * 2; 								\
    typeof((ht).key) _hidden_new_keys =						\
    	CSTL_alloc(_hidden_new_cap * sizeof(*(ht).key));	\
    typeof((ht).value) _hidden_new_vals = 					\
    	CSTL_alloc(_hidden_new_cap * sizeof(*(ht).value));	\
    uint8_t *_hidden_new_state = 							\
    	calloc(_hidden_new_cap, sizeof(uint8_t)); 			\
                                                           	\
    if (!_hidden_new_keys || !_hidden_new_vals || !_hidden_new_state) {\
        fprintf(stderr, "Memory allocation failed\n");     	\
        exit(EXIT_FAILURE);                                	\
    }                                                      	\
                                                           	\
    for (size_t _hidden_i = 0; _hidden_i < (ht).capacity; _hidden_i++) {\
        if ((ht).state && (ht).state[_hidden_i] == 1) {    	\
            size_t _hidden_idx = 							\
            	hash_function((ht).key[_hidden_i], _hidden_new_cap);\
            while (_hidden_new_state[_hidden_idx] == 1) { 	\
                _hidden_idx = (_hidden_idx + 1) % _hidden_new_cap;\
            }                                              	\
            _hidden_new_keys[_hidden_idx] = (ht).key[_hidden_i];\
            _hidden_new_vals[_hidden_idx] = (ht).value[_hidden_i];\
            _hidden_new_state[_hidden_idx] = 1;				\
        }                                                  	\
    }                                                      	\
                                                           	\
    CSTL_dealloc((ht).key);                              	\
    CSTL_dealloc((ht).value);                             	\
    CSTL_dealloc((ht).state);								\
                                                           	\
    (ht).key = _hidden_new_keys;                           	\
    (ht).value = _hidden_new_vals;                         	\
    (ht).state = _hidden_new_state;                        	\
    (ht).capacity = _hidden_new_cap;                       	\
})

#define hashtable_insert(ht, key_, value_) ({              	\
    if ((ht).count * 2 >= (ht).capacity) {                	\
        hashtable_expand(ht);                             	\
    }                                                     	\
    typeof(*(ht).key) _hidden_k = (key_);					\
    size_t _hidden_idx = hash_function(_hidden_k, (ht).capacity);\
    size_t _hidden_tomb = (ht).capacity;					\
    size_t _hidden_steps = 0;								\
    while ((ht).state[_hidden_idx] != 0 && _hidden_steps < (ht).capacity) {\
        if ((ht).state[_hidden_idx] == 1 && (ht).key[_hidden_idx] == _hidden_k) {\
            break;											\
        }													\
        if ((ht).state[_hidden_idx] == 2 && _hidden_tomb == (ht).capacity) {\
            _hidden_tomb = _hidden_idx;						\
        }													\
        _hidden_idx = (_hidden_idx + 1) % (ht).capacity;   	\
        _hidden_steps++;									\
    }                                                     	\
    if ((ht).state[_hidden_idx] != 1 || _hidden_steps == (ht).capacity) {\
        if (_hidden_tomb != (ht).capacity) {				\
            _hidden_idx = _hidden_tomb;						\
        }													\
        (ht).count++;										\
        (ht).state[_hidden_idx] = 1;						\
    }                                                     	\
    (ht).key[_hidden_idx] = _hidden_k;                     	\
    (ht).value[_hidden_idx] = (value_);                    	\
})

#define hashtable_find(ht, key_) ({                    		\
    typeof((ht).value) _hidden_res = NULL;             		\
    if ((ht).capacity && (ht).state) {                		\
        typeof(*(ht).key) _hidden_k = (key_);				\
        size_t _hidden_idx = hash_function(_hidden_k, (ht).capacity);\
        size_t _hidden_steps = 0;							\
        while ((ht).state[_hidden_idx] != 0 && _hidden_steps < (ht).capacity) {\
            if ((ht).state[_hidden_idx] == 1 && (ht).key[_hidden_idx] == _hidden_k) {\
                _hidden_res = &(ht).value[_hidden_idx];		\
                break;                                		\
            }                                        		\
            _hidden_idx = (_hidden_idx + 1) % (ht).capacity;\
            _hidden_steps++;								\
        }                                            		\
    }                                                		\
    _hidden_res;                                     		\
})

#define hashtable_remove(ht, key_) ({                 		\
    bool _hidden_ret = false;                        		\
    if ((ht).capacity && (ht).state) {               		\
        typeof(*(ht).key) _hidden_k = (key_);				\
        size_t _hidden_idx = hash_function(_hidden_k, (ht).capacity);\
        size_t _hidden_steps = 0;							\
        while ((ht).state[_hidden_idx] != 0 && _hidden_steps < (ht).capacity) {\
            if ((ht).state[_hidden_idx] == 1 && (ht).key[_hidden_idx] == _hidden_k) {\
                (ht).state[_hidden_idx] = 2;         		\
                (ht).count--;                        		\
                _hidden_ret = true;                  		\
                break;                               		\
            }                                       		\
            _hidden_idx = (_hidden_idx + 1) % (ht).capacity;\
            _hidden_steps++;								\
        }                                           		\
    }                                               		\
    _hidden_ret;                                    		\
})

#define destroy_hashtable(ht) ({                    		\
    CSTL_dealloc((ht).key); CSTL_dealloc((ht).value);		\
    CSTL_dealloc((ht).state);								\
    (ht).key = NULL; (ht).value = NULL; (ht).state = NULL;	\
    (ht).count = 0; (ht).capacity = 0;             			\
})

#define hashset(T) struct hashset_##T {   					\
    T *data;                          						\
    uint8_t *state;                   						\
    size_t count;                     						\
    size_t capacity;                  						\
}

#define create_hashset(T) ({								\
    (hashset(T)) {											\
        .data = NULL,                     					\
        .state = NULL,                    					\
        .count = 0,                        					\
        .capacity = 0,                     					\
    };                                    					\
})

#define hashset_function(value, cap) ((size_t)(value) % (cap))

#define hashset_expand(hs) ({ 	        					\
    size_t _hidden_new_cap = ((hs).capacity == 0) ? 		\
    	4 : (hs).capacity * 2; 								\
    typeof((hs).data) _hidden_new_data =					\
    	CSTL_alloc(_hidden_new_cap * sizeof(*(hs).data));	\
    uint8_t *_hidden_new_state = 							\
    	calloc(_hidden_new_cap, sizeof(uint8_t)); 			\
    if (!_hidden_new_data || !_hidden_new_state) {    		\
        fprintf(stderr, "Memory allocation failed\n"); 		\
        exit(EXIT_FAILURE);              					\
    }                                    					\
    for (size_t _hidden_i = 0; _hidden_i < (hs).capacity; _hidden_i++) {\
        if ((hs).state && (hs).state[_hidden_i] == 1) {     \
            size_t _hidden_idx =							\
            	hashset_function((hs).data[_hidden_i], _hidden_new_cap);\
            while (_hidden_new_state[_hidden_idx] == 1) { 	\
                _hidden_idx = (_hidden_idx + 1) % _hidden_new_cap;\
            }                            					\
            _hidden_new_data[_hidden_idx] = (hs).data[_hidden_i];\
            _hidden_new_state[_hidden_idx] = 1;				\
        }                                					\
    }                                    					\
    CSTL_dealloc((hs).data);              					\
    CSTL_dealloc((hs).state);								\
    (hs).data = _hidden_new_data;                			\
    (hs).state = _hidden_new_state;							\
    (hs).capacity = _hidden_new_cap;        				\
})

#define hashset_insert(hs, value) ({	  					\
    if ((hs).count * 2 >= (hs).capacity) { 					\
        hashset_expand(hs);		           					\
    }                                    					\
    typeof(*(hs).data) _hidden_v = (value);					\
    size_t _hidden_idx = hashset_function(_hidden_v, (hs).capacity);\
    size_t _hidden_tomb = (hs).capacity;					\
    size_t _hidden_steps = 0;								\
    while ((hs).state[_hidden_idx] != 0 && _hidden_steps < (hs).capacity) {\
        if ((hs).state[_hidden_idx] == 1 && (hs).data[_hidden_idx] == _hidden_v) {\
            break;											\
        }													\
        if ((hs).state[_hidden_idx] == 2 && _hidden_tomb == (hs).capacity) {\
            _hidden_tomb = _hidden_idx;						\
        }													\
        _hidden_idx = (_hidden_idx + 1) % (hs).capacity; 	\
        _hidden_steps++;									\
    }                                    					\
    if ((hs).state[_hidden_idx] != 1 || _hidden_steps == (hs).capacity) {\
        if (_hidden_tomb != (hs).capacity) {				\
            _hidden_idx = _hidden_tomb;						\
        }													\
        (hs).count++;										\
        (hs).state[_hidden_idx] = 1;						\
    }                                    					\
    (hs).data[_hidden_idx] = _hidden_v;            			\
})

#define hashset_contains(hs, value) ({   					\
    bool _hidden_found = false;          					\
    if ((hs).capacity && (hs).state) {   					\
        typeof(*(hs).data) _hidden_v = (value);				\
        size_t _hidden_idx = hashset_function(_hidden_v, (hs).capacity);\
        size_t _hidden_steps = 0;							\
        while ((hs).state[_hidden_idx] != 0 && _hidden_steps < (hs).capacity) {\
            if ((hs).state[_hidden_idx] == 1 && (hs).data[_hidden_idx] == _hidden_v) {\
                _hidden_found = true;    					\
                break;                   					\
            }                            					\
            _hidden_idx = (_hidden_idx + 1) % (hs).capacity;\
            _hidden_steps++;								\
        }                                					\
    }                                    					\
    _hidden_found;                       					\
})

#define hashset_remove(hs, value) ({     					\
    bool _hidden_ret = false;            					\
    if ((hs).capacity && (hs).state) {   					\
        typeof(*(hs).data) _hidden_v = (value);				\
        size_t _hidden_idx = hashset_function(_hidden_v, (hs).capacity);\
        size_t _hidden_steps = 0;							\
        while ((hs).state[_hidden_idx] != 0 && _hidden_steps < (hs).capacity) {\
            if ((hs).state[_hidden_idx] == 1 && (hs).data[_hidden_idx] == _hidden_v) {\
                (hs).state[_hidden_idx] = 2;				\
                (hs).count--;            					\
                _hidden_ret = true;      					\
                break;                   					\
            }                            					\
            _hidden_idx = (_hidden_idx + 1) % (hs).capacity;\
            _hidden_steps++;								\
        }                                					\
    }                                    					\
    _hidden_ret;                         					\
})

#define destroy_hashset(hs) ({           					\
    CSTL_dealloc((hs).data);             					\
    CSTL_dealloc((hs).state);								\
    (hs).data = NULL;                     					\
    (hs).state = NULL;										\
    (hs).count = 0;                       					\
    (hs).capacity = 0;                    					\
})

#define linked_list(T) struct linked_list_##T {  			\
    T value;                                    			\
    struct linked_list_##T *next;               			\
}

#define create_linked_list(T) (NULL)

#define linked_list_prepend(head, element) ({         		\
    typeof(head) new_node = CSTL_alloc(sizeof(*head)); 		\
    if (!new_node) {                                  		\
        fprintf(stderr, "Memory allocation failed\n");		\
        exit(EXIT_FAILURE);                           		\
    }                                                 		\
    new_node->value = element;                        		\
    new_node->next = head;                            		\
    head = new_node;                                  		\
    head;                                             		\
})

#define linked_list_append(head, element) ({          		\
    typeof(head) new_node = CSTL_alloc(sizeof(*head)); 		\
    if (!new_node) {                                  		\
        fprintf(stderr, "Memory allocation failed\n");		\
        exit(EXIT_FAILURE);                           		\
    }                                                 		\
    new_node->value = element;                        		\
    new_node->next = NULL;                            		\
    if (!head) {                                      		\
        head = new_node;                              		\
    } else {                                          		\
        typeof(head) temp = head;                     		\
        while (temp->next) { temp = temp->next; }     		\
        temp->next = new_node;                        		\
    }                                                 		\
    head;                                             		\
})

#define linked_list_remove(head, target) ({           		\
    typeof(head) temp = head, prev = NULL;            		\
    bool return_value = false;                        		\
    while (temp && temp->value != target) {           		\
        prev = temp;                                  		\
        temp = temp->next;                            		\
    }                                                 		\
    if (temp) {                                       		\
        if (prev) {                                   		\
            prev->next = temp->next;                  		\
        } else {                                      		\
            head = temp->next;                        		\
        }                                             		\
        CSTL_dealloc(temp);                           		\
        return_value = true;                          		\
    }                                                 		\
    return_value;                                     		\
})

#define linked_list_find(head, target) ({             		\
    typeof(head) temp = head;                         		\
    while (temp && temp->value != target) {           		\
        temp = temp->next;                            		\
    }                                                 		\
    temp;                                             		\
})

#define destroy_linked_list(head) ({                  		\
    typeof(head) temp;                                		\
    while (head) {                                    		\
        temp = head;                                  		\
        head = head->next;                            		\
        CSTL_dealloc(temp);                           		\
    }                                                 		\
    head = NULL;                                      		\
})


#define queue(T) struct queue_##T {         				\
    T *data;                               					\
    size_t head;                           					\
    size_t tail;                           					\
    size_t capacity;                       					\
}

#define create_queue(T) ({                  				\
    (queue(T)) {                            				\
        .data = NULL,                        				\
        .head = 0,                           				\
        .tail = 0,                           				\
        .capacity = 0,                       				\
    };                                      				\
})

#define queue_is_empty(q) ((q).head == (q).tail)

#define queue_size(q) (((q).tail >= (q).head) ? 			\
                        ((q).tail - (q).head) :  			\
                        ((q).capacity -						\
                        (q).head + (q).tail))

#define queue_expand(q) ({                                  \
    size_t _hidden_new_cap = (q).capacity ? 				\
    	(q).capacity * 2 : 4; 								\
    size_t _hidden_old_size = (q).capacity ? queue_size(q) : 0;\
    void *_hidden_new_data = 								\
    	CSTL_alloc(_hidden_new_cap * sizeof((q).data[0])); 	\
    if (!_hidden_new_data) {                                \
        fprintf(stderr, "Memory allocation failed\n");      \
        exit(EXIT_FAILURE);                                 \
    }                                                       \
    if ((q).capacity) {                                     \
        for (size_t _hidden_i = 0; _hidden_i < _hidden_old_size; _hidden_i++) {\
            ((typeof((q).data))_hidden_new_data)[_hidden_i] = \
            	(q).data[(q).head]; 						\
            (q).head = ((q).head + 1) % (q).capacity;       \
        }                                                   \
        CSTL_dealloc((q).data);                             \
    }                                                       \
    (q).data = _hidden_new_data;                            \
    (q).head = 0;                                           \
    (q).tail = _hidden_old_size;                            \
    (q).capacity = _hidden_new_cap;                        	\
})

#define queue_enqueue(q, element) ({                      	\
	if((q).capacity == 0) {									\
		(q).data = CSTL_alloc(4 * sizeof(*((q).data)));		\
		(q).capacity = 4;									\
		if(!(q).data) {										\
			fprintf(stderr, "Memory allocation failed\n");	\
			exit(EXIT_FAILURE);								\
		}													\
	}														\
    bool return_value = false;                            	\
    if (((q).tail + 1) % (q).capacity == (q).head) {      	\
        queue_expand(q);                                  	\
    }                                                     	\
    (q).data[(q).tail] = element;                         	\
    (q).tail = ((q).tail + 1) % (q).capacity;            	\
    return_value = true;                                  	\
    return_value;                                         	\
})

#define queue_dequeue(q) ({                               	\
    bool return_value = false;                            	\
    if (!queue_is_empty(q)) {                             	\
        (q).head = ((q).head + 1) % (q).capacity;        	\
        return_value = true;                              	\
    }                                                     	\
    return_value;                                         	\
})

#define queue_front(q) ({                                 	\
    typeof((q).data[0]) return_value;                    	\
    if (queue_is_empty(q)) {                             	\
        fprintf(stderr, "Error: Queue is empty\n");      	\
        exit(EXIT_FAILURE);                              	\
    }                                                    	\
    return_value = (q).data[(q).head];                   	\
    return_value;                                        	\
})

#define destroy_queue(q) ({                              	\
    if ((q).data) { CSTL_dealloc((q).data); }           	\
    (q).data = NULL;                                    	\
    (q).head = 0;                                       	\
    (q).tail = 0;                                       	\
    (q).capacity = 0;                                   	\
})

#define deque(T) struct deque_##T { 						\
    T *data;                        						\
    size_t front;                    						\
    size_t back;                     						\
    size_t capacity;                  						\
}

#define create_deque(T) ({            						\
    (deque(T)) {                      						\
        .data = NULL,                  						\
        .front = 0,                     					\
        .back = 0,                      					\
        .capacity = 0,                  					\
    };                                 						\
})

#define deque_is_empty(dq) ((dq).front == (dq).back)

#define deque_expand(dq, T) ({                     			\
    size_t new_capacity = (dq).capacity ? 					\
    (dq).capacity * 2 : 4; 									\
    T *new_data = CSTL_alloc(new_capacity * sizeof(T)); 	\
    if (!new_data) {                               			\
        fprintf(stderr, "Memory allocation failed\n"); 		\
        exit(EXIT_FAILURE);                        			\
    }                                              			\
    size_t size = ((dq).back >= (dq).front) ?      			\
                  ((dq).back - (dq).front) :       			\
                  ((dq).capacity - (dq).front + (dq).back); \
    for (size_t i = 0; i < size; i++) {           			\
        new_data[i] = (dq).data[(dq).front];      			\
        (dq).front = ((dq).front + 1) % (dq).capacity; 		\
    }                                              			\
    CSTL_dealloc((dq).data);                       			\
    (dq).data = new_data;                         			\
    (dq).front = 0;                               			\
    (dq).back = size;                             			\
    (dq).capacity = new_capacity;                 			\
})

#define deque_push_front(dq, element, T) ({       			\
	if((dq).capacity == 0) {								\
		(dq).data = CSTL_alloc(sizeof(*((dq).data)) * 4);	\
		(dq).capacity = 4;									\
		if(!(dq).data) {									\
			fprintf(stderr, "Memory allocation failed\n");	\
			exit(EXIT_FAILURE);								\
		}													\
	}														\
    if (((dq).back + 1) % (dq).capacity == (dq).front) { 	\
        deque_expand(dq, T);                      			\
    }                                             			\
    (dq).front = ((dq).front - 1 + 							\
    	(dq).capacity) % (dq).capacity; 					\
    (dq).data[(dq).front] = element;              			\
})

#define deque_push_back(dq, element, T) ({        			\
	if((dq).capacity == 0) {								\
		(dq).data = CSTL_alloc(sizeof(*((dq).data)) * 4);	\
		(dq).capacity = 4;									\
		if(!(dq).data) {									\
			fprintf(stderr, "Memory allocation failed\n");	\
			exit(EXIT_FAILURE);								\
		}													\
	}														\
    if (((dq).back + 1) % (dq).capacity == (dq).front) { 	\
        deque_expand(dq, T);                      			\
    }                                             			\
    (dq).data[(dq).back] = element;               			\
    (dq).back = ((dq).back + 1) % (dq).capacity;  			\
})

#define deque_pop_front(dq) ({                    			\
    bool return_value = false;                     			\
    if (!deque_is_empty(dq)) {                     			\
        (dq).front = ((dq).front + 1) % (dq).capacity; 		\
        return_value = true;                        		\
    }                                              			\
    return_value;                                  			\
})

#define deque_pop_back(dq) ({                     			\
    bool return_value = false;                     			\
    if (!deque_is_empty(dq)) {                     			\
        (dq).back = ((dq).back - 1 + (dq).capacity) 		\
        % (dq).capacity; 									\
        return_value = true;                        		\
    }                                              			\
    return_value;                                  			\
})

#define deque_front(dq) ({                        			\
    typeof((dq).data[0]) return_value;            			\
    if (deque_is_empty(dq)) {                     			\
        fprintf(stderr, "Error: Deque is empty\n"); 		\
        exit(EXIT_FAILURE);                        			\
    }                                             			\
    return_value = (dq).data[(dq).front];         			\
    return_value;                                 			\
})

#define deque_back(dq) ({                         			\
    typeof((dq).data[0]) return_value;            			\
    if (deque_is_empty(dq)) {                     			\
        fprintf(stderr, "Error: Deque is empty\n"); 		\
        exit(EXIT_FAILURE);                        			\
    }                                             			\
    return_value = (dq).data[((dq).back - 1 + 				\
    	(dq).capacity) % (dq).capacity]; 					\
    return_value;                                 			\
})

#define destroy_deque(dq) ({                      			\
    if ((dq).data) { CSTL_dealloc((dq).data); }   			\
    (dq).data = NULL;                             			\
    (dq).front = 0;                               			\
    (dq).back = 0;                                			\
    (dq).capacity = 0;                            			\
})

#define priority_queue(T) struct priority_queue_##T { 		\
    T *data;                                          		\
    size_t count;                                     		\
    size_t capacity;                                  		\
}

#define create_priority_queue(T) ({                   		\
    (priority_queue(T)) {                             		\
        .data = NULL,                                 		\
        .count = 0,                                   		\
        .capacity = 0,                                		\
    };                                               		\
})

#define swap(a, b) ({ typeof(a) temp = a; a = b; b = temp; })

#define priority_queue_expand(pq, T) ({               		\
    size_t new_capacity = ((pq).capacity == 0) ? 			\
    	4 : (pq).capacity * 2; 								\
    T *new_data = CSTL_alloc(new_capacity * sizeof(T)); 	\
    if (!new_data) {                                  		\
        fprintf(stderr, "Memory allocation failed\n"); 		\
        exit(EXIT_FAILURE);                           		\
    }                                                 		\
    for (size_t i = 0; i < (pq).count; i++) new_data[i] = 	\
    	(pq).data[i]; 										\
    CSTL_dealloc((pq).data);                          		\
    (pq).data = new_data;                            		\
    (pq).capacity = new_capacity;                    		\
})

#define priority_queue_push(pq, element, T) ({       		\
    if ((pq).count == (pq).capacity) {              		\
        priority_queue_expand(pq, T);               		\
    }                                               		\
    size_t i = (pq).count++;                        		\
    (pq).data[i] = element;                         		\
    while (i > 0) {                                 		\
        size_t parent = (i - 1) / 2;                		\
        if ((pq).data[parent] <= (pq).data[i]) break; 		\
        swap((pq).data[i], (pq).data[parent]);      		\
        i = parent;                                 		\
    }                                               		\
})

#define priority_queue_pop(pq) ({                   		\
    bool return_value = false;                      		\
    if ((pq).count > 0) {                           		\
        (pq).data[0] = (pq).data[--(pq).count];     		\
        size_t i = 0;                               		\
        while (2 * i + 1 < (pq).count) {            		\
            size_t child = 2 * i + 1;               		\
            if (child + 1 < (pq).count && 					\
            	(pq).data[child + 1] < (pq).data[child]) 	\
                child++;                            		\
            if ((pq).data[i] <= (pq).data[child]) break; 	\
            swap((pq).data[i], (pq).data[child]);   		\
            i = child;                              		\
        }                                           		\
        return_value = true;                        		\
    }                                               		\
    return_value;                                   		\
})

#define priority_queue_top(pq) ({                   		\
    if ((pq).count == 0) {                          		\
        fprintf(stderr, "Error: Priority queue is empty\n");\
        exit(EXIT_FAILURE);                         		\
    }                                               		\
    (pq).data[0];                                   		\
})

#define destroy_priority_queue(pq) ({               		\
    if ((pq).data) CSTL_dealloc((pq).data);         		\
    (pq).data = NULL;                               		\
    (pq).count = 0;                                 		\
    (pq).capacity = 0;                              		\
})


#define pair(T1, T2) struct pair_##T1##_##T2 {  			\
    T1 first;                               				\
    T2 second;                              				\
}

#define span(T) struct span_##T { 							\
    T *data;                     							\
    size_t size;                 							\
}

#define option(T) struct option_##T { 						\
	T value;												\
	bool valid;												\
}

#define some(val) { .value = val, .valid = true, }
#define none { .valid = false, }

#define result(T1, T2) struct result_##T1##_##T2 {			\
	T1 value;												\
	T2 error;												\
}

#endif // _CSTL_H_
