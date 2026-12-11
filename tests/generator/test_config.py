import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent.parent))
import cvx_generator as generator


def da(**overrides):
    base = {
        "template": "dynamic_array",
        "value_type": "int",
        "struct_name": "my_array",
        "prefix": "ma",
    }
    base.update(overrides)
    return base


def ht(**overrides):
    base = {
        "template": "hashtable",
        "key_type": "int",
        "value_type": "int",
        "struct_name": "my_map",
        "prefix": "mm",
        "options": {"collision": "open_addressing"},
    }
    base.update(overrides)
    return base


class TestValidateConfig(unittest.TestCase):
    def test_valid_minimal_dynamic_array(self):
        result = generator.validate_config({"instantiations": [da()]})
        self.assertEqual(result[0]["struct_name"], "my_array")
        self.assertEqual(result[0]["case"], {"function": "snake_case", "struct": "snake_case"})
        self.assertEqual(result[0]["out_dir"], {"headers": ".", "sources": "."})

    def test_valid_hashtable_requires_options(self):
        result = generator.validate_config({"instantiations": [ht()]})
        self.assertEqual(
            result[0]["options"], {"collision": "open_addressing", "kind": "map"}
        )

    def test_upper_camel_case_is_a_valid_case(self):
        result = generator.validate_config(
            {"instantiations": [da(case={"function": "PascalCase", "struct": "PascalCase"})]}
        )
        self.assertEqual(result[0]["case"], {"function": "PascalCase", "struct": "PascalCase"})

    def test_case_keys_can_differ(self):
        result = generator.validate_config(
            {"instantiations": [da(case={"function": "snake_case", "struct": "PascalCase"})]}
        )
        self.assertEqual(result[0]["case"], {"function": "snake_case", "struct": "PascalCase"})

    def test_missing_case_key_defaults_to_snake_case(self):
        result = generator.validate_config({"instantiations": [da(case={"struct": "camelCase"})]})
        self.assertEqual(result[0]["case"], {"function": "snake_case", "struct": "camelCase"})

    def test_case_as_string_errors(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(case="snake_case")]})

    def test_unknown_case_key_errors(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(case={"enum": "PascalCase"})]})

    def test_valid_circular_buffer(self):
        result = generator.validate_config(
            {"instantiations": [da(template="circular_buffer", struct_name="my_ring")]}
        )
        self.assertEqual(result[0]["template"], "circular_buffer")
        self.assertEqual(result[0]["value_type"], "int")

    def test_circular_buffer_requires_value_type(self):
        bad = da(template="circular_buffer")
        del bad["value_type"]
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [bad]})

    def test_circular_buffer_rejects_options(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config(
                {"instantiations": [da(template="circular_buffer", options={"kind": "map"})]}
            )

    def test_valid_linked_list(self):
        for node in ("single", "double"):
            result = generator.validate_config(
                {"instantiations": [da(template="linked_list", options={"node": node})]}
            )
            self.assertEqual(result[0]["options"], {"node": node})

    def test_linked_list_requires_node_option(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(template="linked_list")]})

    def test_linked_list_unknown_node_option_errors(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config(
                {"instantiations": [da(template="linked_list", options={"node": "triple"})]}
            )

    def test_valid_binary_heap(self):
        result = generator.validate_config({"instantiations": [da(template="binary_heap")]})
        self.assertEqual(result[0]["template"], "binary_heap")

    def test_valid_segment_tree(self):
        result = generator.validate_config({"instantiations": [da(template="segment_tree")]})
        self.assertEqual(result[0]["template"], "segment_tree")

    def test_segment_tree_requires_value_type(self):
        bad = da(template="segment_tree")
        del bad["value_type"]
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [bad]})

    def test_binary_heap_requires_value_type(self):
        bad = da(template="binary_heap")
        del bad["value_type"]
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [bad]})

    def test_hashtable_missing_options_axis_errors(self):
        bad = ht()
        del bad["options"]
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [bad]})

    def test_hashtable_unknown_axis_errors(self):
        bad = ht(options={"collision": "open_addressing", "nonexistent_axis": "x"})
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [bad]})

    def test_hashtable_unknown_option_name_errors(self):
        bad = ht(options={"collision": "quantum_probing"})
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [bad]})

    def test_hashtable_separate_chaining_is_a_valid_option(self):
        result = generator.validate_config(
            {"instantiations": [ht(options={"collision": "separate_chaining"})]}
        )
        self.assertEqual(
            result[0]["options"], {"collision": "separate_chaining", "kind": "map"}
        )

    def test_hashtable_kind_defaults_to_map(self):
        result = generator.validate_config({"instantiations": [ht()]})
        self.assertEqual(result[0]["options"]["kind"], "map")

    def test_hashtable_kind_set_requires_no_value_type(self):
        bad = ht(options={"collision": "open_addressing", "kind": "set"})
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [bad]})

    def test_hashtable_kind_set_without_value_type_is_valid(self):
        config = ht(options={"collision": "open_addressing", "kind": "set"})
        del config["value_type"]
        result = generator.validate_config({"instantiations": [config]})
        self.assertIsNone(result[0]["value_type"])
        self.assertEqual(result[0]["options"]["kind"], "set")

    def test_hashtable_kind_map_requires_value_type(self):
        config = ht(options={"collision": "open_addressing", "kind": "map"})
        del config["value_type"]
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [config]})

    def test_skiplist_kind_defaults_to_map(self):
        result = generator.validate_config({"instantiations": [ht(template="skiplist", options={})]})
        self.assertEqual(result[0]["options"], {"kind": "map"})

    def test_skiplist_kind_set_without_value_type_is_valid(self):
        config = ht(template="skiplist", options={"kind": "set"})
        del config["value_type"]
        result = generator.validate_config({"instantiations": [config]})
        self.assertIsNone(result[0]["value_type"])

    def test_skiplist_kind_set_requires_no_value_type(self):
        bad = ht(template="skiplist", options={"kind": "set"})
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [bad]})

    def test_skiplist_kind_map_requires_value_type(self):
        config = ht(template="skiplist", options={})
        del config["value_type"]
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [config]})

    def test_unknown_template_errors(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(template="avl_tree")]})

    def test_missing_required_field_errors(self):
        bad = da()
        del bad["value_type"]
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [bad]})

    def test_bad_struct_name_not_an_identifier_errors(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(struct_name="not an identifier")]})

    def test_invalid_case_errors(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(case={"function": "kebab-case"})]})

    def test_empty_instantiations_errors(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": []})

    def test_missing_instantiations_key_errors(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({})

    def test_batch_multiple_instantiations(self):
        result = generator.validate_config({"instantiations": [da(), ht()]})
        self.assertEqual(len(result), 2)

    def test_includes_defaults_to_empty_list(self):
        result = generator.validate_config({"instantiations": [da()]})
        self.assertEqual(result[0]["includes"], [])

    def test_includes_accepts_a_list_of_strings(self):
        result = generator.validate_config({"instantiations": [da(includes=["types.h", "<stdint.h>"])]})
        self.assertEqual(result[0]["includes"], ["types.h", "<stdint.h>"])

    def test_includes_rejects_non_list(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(includes="types.h")]})

    def test_includes_rejects_non_string_entries(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(includes=[123])]})

    def test_file_name_defaults_to_none(self):
        result = generator.validate_config({"instantiations": [da()]})
        self.assertIsNone(result[0]["file_name"])

    def test_file_name_accepted_independently_of_struct_name(self):
        result = generator.validate_config(
            {"instantiations": [da(struct_name="CharMap", file_name="char_map")]}
        )
        self.assertEqual(result[0]["struct_name"], "CharMap")
        self.assertEqual(result[0]["file_name"], "char_map")

    def test_file_name_must_be_a_valid_identifier(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(file_name="not a valid name")]})

    def test_file_name_must_be_a_string(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(file_name=123)]})


class TestOutDir(unittest.TestCase):
    def test_string_applies_to_both_kinds(self):
        result = generator.validate_config({"instantiations": [da(out_dir="gen")]})
        self.assertEqual(result[0]["out_dir"], {"headers": "gen", "sources": "gen"})

    def test_object_separates_headers_and_sources(self):
        out_dir = {"headers": "include", "sources": "src"}
        result = generator.validate_config({"instantiations": [da(out_dir=out_dir)]})
        self.assertEqual(result[0]["out_dir"], out_dir)

    def test_global_out_dir_is_the_default(self):
        result = generator.validate_config(
            {"out_dir": {"headers": "include", "sources": "src"}, "instantiations": [da(), ht()]}
        )
        for inst in result:
            self.assertEqual(inst["out_dir"], {"headers": "include", "sources": "src"})

    def test_instance_out_dir_overrides_global(self):
        result = generator.validate_config(
            {"out_dir": {"headers": "include", "sources": "src"}, "instantiations": [da(out_dir="gen"), ht()]}
        )
        self.assertEqual(result[0]["out_dir"], {"headers": "gen", "sources": "gen"})
        self.assertEqual(result[1]["out_dir"], {"headers": "include", "sources": "src"})

    def test_rejects_object_missing_a_kind(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(out_dir={"headers": "include"})]})

    def test_rejects_object_with_unknown_kind(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config(
                {"instantiations": [da(out_dir={"headers": "include", "sources": "src", "docs": "doc"})]}
            )

    def test_rejects_non_string_folder(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(out_dir={"headers": "include", "sources": 1})]})

    def test_rejects_invalid_global_out_dir(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"out_dir": ["include"], "instantiations": [da()]})


GC_ALLOC = {"includes": ["<gc.h>"], "malloc": "GC_MALLOC", "realloc": "GC_REALLOC", "free": "GC_FREE"}


class TestAlloc(unittest.TestCase):
    def test_defaults_to_none(self):
        result = generator.validate_config({"instantiations": [da()]})
        self.assertIsNone(result[0]["alloc"])

    def test_accepts_all_three_hooks(self):
        result = generator.validate_config({"instantiations": [da(alloc=GC_ALLOC)]})
        self.assertEqual(result[0]["alloc"], GC_ALLOC)

    def test_includes_defaults_to_empty_list(self):
        alloc = {"malloc": "my_malloc", "realloc": "my_realloc", "free": "my_free"}
        result = generator.validate_config({"instantiations": [da(alloc=alloc)]})
        self.assertEqual(result[0]["alloc"], {**alloc, "includes": []})

    def test_global_alloc_is_the_default(self):
        result = generator.validate_config({"alloc": GC_ALLOC, "instantiations": [da(), ht()]})
        for inst in result:
            self.assertEqual(inst["alloc"], GC_ALLOC)

    def test_instance_alloc_overrides_global(self):
        alloc = {"malloc": "my_malloc", "realloc": "my_realloc", "free": "my_free"}
        result = generator.validate_config({"alloc": GC_ALLOC, "instantiations": [da(alloc=alloc), ht()]})
        self.assertEqual(result[0]["alloc"]["malloc"], "my_malloc")
        self.assertEqual(result[1]["alloc"], GC_ALLOC)

    def test_instance_null_opts_out_of_global(self):
        result = generator.validate_config({"alloc": GC_ALLOC, "instantiations": [da(alloc=None)]})
        self.assertIsNone(result[0]["alloc"])

    def test_rejects_missing_hook(self):
        for hook in generator.ALLOC_HOOKS:
            alloc = {k: v for k, v in GC_ALLOC.items() if k != hook}
            with self.subTest(hook=hook), self.assertRaises(generator.ConfigError):
                generator.validate_config({"instantiations": [da(alloc=alloc)]})

    def test_rejects_hook_that_is_not_an_identifier(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(alloc={**GC_ALLOC, "free": "free(ptr)"})]})

    def test_rejects_unknown_key(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(alloc={**GC_ALLOC, "calloc": "GC_MALLOC"})]})

    def test_rejects_non_object(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(alloc="GC_MALLOC")]})

    def test_rejects_non_list_includes(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"instantiations": [da(alloc={**GC_ALLOC, "includes": "<gc.h>"})]})

    def test_rejects_invalid_global_alloc(self):
        with self.assertRaises(generator.ConfigError):
            generator.validate_config({"alloc": {"malloc": "GC_MALLOC"}, "instantiations": [da()]})


if __name__ == "__main__":
    unittest.main()
