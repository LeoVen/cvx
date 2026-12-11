#ifndef CVX_NAMES_H
#define CVX_NAMES_H

#ifdef CVX_STRUCT_NAMES_PASCALCASE

#define NAME_entry Entry
#define NAME_internal Internal
#define NAME_iter Iter
#define NAME_node Node
#define NAME_vtabk VtabK
#define NAME_vtabv VtabV

#elif defined(CVX_STRUCT_NAMES_CAMELCASE)

#define NAME_entry entry
#define NAME_internal internal
#define NAME_iter iter
#define NAME_node node
#define NAME_vtabk vtabK
#define NAME_vtabv vtabV

#else

#define NAME_entry _entry
#define NAME_internal _internal
#define NAME_iter _iter
#define NAME_node _node
#define NAME_vtabk _vtabk
#define NAME_vtabv _vtabv

#endif

#ifdef CVX_FUNC_NAMES_PASCALCASE

#define NAME_all All
#define NAME_append Append
#define NAME_back Back
#define NAME_build Build
#define NAME_capacity Capacity
#define NAME_clear Clear
#define NAME_clone Clone
#define NAME_compare Compare
#define NAME_contains Contains
#define NAME_count Count
#define NAME_drop Drop
#define NAME_empty Empty
#define NAME_find Find
#define NAME_front Front
#define NAME_full Full
#define NAME_get Get
#define NAME_get_ref GetRef
#define NAME_heapify Heapify
#define NAME_index_of IndexOf
#define NAME_init Init
#define NAME_insert Insert
#define NAME_insert_after InsertAfter
#define NAME_insert_before InsertBefore
#define NAME_insert_copy InsertCopy
#define NAME_is_linearized IsLinearized
#define NAME_iter_back IterBack
#define NAME_iter_front IterFront
#define NAME_iter_key IterKey
#define NAME_iter_next IterNext
#define NAME_iter_prev IterPrev
#define NAME_iter_remove IterRemove
#define NAME_iter_val IterVal
#define NAME_linearize Linearize
#define NAME_load Load
#define NAME_lower_bound LowerBound
#define NAME_max_right MaxRight
#define NAME_merge Merge
#define NAME_min_left MinLeft
#define NAME_peek Peek
#define NAME_pop Pop
#define NAME_pop_back PopBack
#define NAME_pop_front PopFront
#define NAME_prepend Prepend
#define NAME_push Push
#define NAME_push_back PushBack
#define NAME_push_front PushFront
#define NAME_push_pop PushPop
#define NAME_query Query
#define NAME_remove Remove
#define NAME_remove_after RemoveAfter
#define NAME_replace Replace
#define NAME_replace_copy ReplaceCopy
#define NAME_reserve Reserve
#define NAME_resize Resize
#define NAME_reverse Reverse
#define NAME_seq_push SeqPush
#define NAME_set Set
#define NAME_set_capacity SetCapacity
#define NAME_shrink Shrink
#define NAME_sort Sort
#define NAME_splice Splice
#define NAME_steal Steal
#define NAME_sublist Sublist
#define NAME_swap Swap
#define NAME_truncate Truncate
#define NAME_update Update
#define NAME_update_copy UpdateCopy
#define NAME_upsert Upsert
#define NAME_upsert_copy UpsertCopy

#elif defined(CVX_FUNC_NAMES_CAMELCASE)

#define NAME_all all
#define NAME_append append
#define NAME_back back
#define NAME_build build
#define NAME_capacity capacity
#define NAME_clear clear
#define NAME_clone clone
#define NAME_compare compare
#define NAME_contains contains
#define NAME_count count
#define NAME_drop drop
#define NAME_empty empty
#define NAME_find find
#define NAME_front front
#define NAME_full full
#define NAME_get get
#define NAME_get_ref getRef
#define NAME_heapify heapify
#define NAME_index_of indexOf
#define NAME_init init
#define NAME_insert insert
#define NAME_insert_after insertAfter
#define NAME_insert_before insertBefore
#define NAME_insert_copy insertCopy
#define NAME_is_linearized isLinearized
#define NAME_iter_back iterBack
#define NAME_iter_front iterFront
#define NAME_iter_key iterKey
#define NAME_iter_next iterNext
#define NAME_iter_prev iterPrev
#define NAME_iter_remove iterRemove
#define NAME_iter_val iterVal
#define NAME_linearize linearize
#define NAME_load load
#define NAME_lower_bound lowerBound
#define NAME_max_right maxRight
#define NAME_merge merge
#define NAME_min_left minLeft
#define NAME_peek peek
#define NAME_pop pop
#define NAME_pop_back popBack
#define NAME_pop_front popFront
#define NAME_prepend prepend
#define NAME_push push
#define NAME_push_back pushBack
#define NAME_push_front pushFront
#define NAME_push_pop pushPop
#define NAME_query query
#define NAME_remove remove
#define NAME_remove_after removeAfter
#define NAME_replace replace
#define NAME_replace_copy replaceCopy
#define NAME_reserve reserve
#define NAME_resize resize
#define NAME_reverse reverse
#define NAME_seq_push seqPush
#define NAME_set set
#define NAME_set_capacity setCapacity
#define NAME_shrink shrink
#define NAME_sort sort
#define NAME_splice splice
#define NAME_steal steal
#define NAME_sublist sublist
#define NAME_swap swap
#define NAME_truncate truncate
#define NAME_update update
#define NAME_update_copy updateCopy
#define NAME_upsert upsert
#define NAME_upsert_copy upsertCopy

#else

#define NAME_all _all
#define NAME_append _append
#define NAME_back _back
#define NAME_build _build
#define NAME_capacity _capacity
#define NAME_clear _clear
#define NAME_clone _clone
#define NAME_compare _compare
#define NAME_contains _contains
#define NAME_count _count
#define NAME_drop _drop
#define NAME_empty _empty
#define NAME_find _find
#define NAME_front _front
#define NAME_full _full
#define NAME_get _get
#define NAME_get_ref _get_ref
#define NAME_heapify _heapify
#define NAME_index_of _index_of
#define NAME_init _init
#define NAME_insert _insert
#define NAME_insert_after _insert_after
#define NAME_insert_before _insert_before
#define NAME_insert_copy _insert_copy
#define NAME_is_linearized _is_linearized
#define NAME_iter_back _iter_back
#define NAME_iter_front _iter_front
#define NAME_iter_key _iter_key
#define NAME_iter_next _iter_next
#define NAME_iter_prev _iter_prev
#define NAME_iter_remove _iter_remove
#define NAME_iter_val _iter_val
#define NAME_linearize _linearize
#define NAME_load _load
#define NAME_lower_bound _lower_bound
#define NAME_max_right _max_right
#define NAME_merge _merge
#define NAME_min_left _min_left
#define NAME_peek _peek
#define NAME_pop _pop
#define NAME_pop_back _pop_back
#define NAME_pop_front _pop_front
#define NAME_prepend _prepend
#define NAME_push _push
#define NAME_push_back _push_back
#define NAME_push_front _push_front
#define NAME_push_pop _push_pop
#define NAME_query _query
#define NAME_remove _remove
#define NAME_remove_after _remove_after
#define NAME_replace _replace
#define NAME_replace_copy _replace_copy
#define NAME_reserve _reserve
#define NAME_resize _resize
#define NAME_reverse _reverse
#define NAME_seq_push _seq_push
#define NAME_set _set
#define NAME_set_capacity _set_capacity
#define NAME_shrink _shrink
#define NAME_sort _sort
#define NAME_splice _splice
#define NAME_steal _steal
#define NAME_sublist _sublist
#define NAME_swap _swap
#define NAME_truncate _truncate
#define NAME_update _update
#define NAME_update_copy _update_copy
#define NAME_upsert _upsert
#define NAME_upsert_copy _upsert_copy

#endif

#endif
