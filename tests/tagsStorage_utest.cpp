//@file_not_module

//@begin_non_modules
// natl
#define NATL_DISABLE_CONSTEXPR_TESTS
#include <natl/util/testMacros.h>
//@end_non_modules

// natl
#include <natl/util/test.h>
#include <natl/container/array.h>
#include <natl/util/random.h>
#include <natl/util/typePack.h>

// euclase
#include <euclase/tags.h>
#include <euclase/componentRegistry.h>
struct TagsStorageTestSuite : public natl::TestSuite<TagsStorageTestSuite> {
    using storage_type = euclase::Tags;
};
struct BitmapTagsStorageTestSuite : public natl::TestSuite<BitmapTagsStorageTestSuite> {
    using storage_type = euclase::BitmapTags<256>;
};
template<natl::Size N> using StorageTag = euclase::Tag<natl::IntegralConstant<natl::Size, N>>;
template<typename test_suite_type> struct TagsStorageTestSuiteTests {
    using storage_type = typename test_suite_type::storage_type;
    template<natl::Size vCount> static natl::Size countBits(const natl::Array<natl::Bool, vCount>& bits) noexcept {
        natl::Size count = 0;
        for (natl::Bool bit : bits) {
            count += bit;
        }
        return count;
    }
    static void randomizedTagStorageTest(test_suite_type& ts) noexcept {
        storage_type tags;
        ts.assertTrue(tags.empty());
        ts.assertTrue(tags.add<StorageTag<0>>());
        ts.assertFalse(tags.add<StorageTag<0>>());
        ts.assertTrue(tags.add<StorageTag<1>>());
        ts.assertTrue(tags.add<StorageTag<2>>());
        ts.assertTrue(tags.add<StorageTag<3>>());
        ts.assertTrue(tags.add<StorageTag<4>>());
        ts.assertEqual(tags.size(), natl::Size(5));
        auto copied = tags;
        ts.assertTrue(copied.remove<StorageTag<2>>());
        ts.assertTrue(tags.contains<StorageTag<2>>());
        ts.assertEqual(copied.size(), natl::Size(4));
        ts.assertFalse(copied.contains<StorageTag<2>>());
        storage_type moved = natl::move(copied);
        ts.assertTrue(copied.empty());
        ts.assertEqual(moved.size(), natl::Size(4));
        ts.assertTrue(copied.add<StorageTag<7>>());
        moved.unite(copied);
        ts.assertEqual(moved.size(), natl::Size(5));
        moved.unite(moved);
        ts.assertEqual(moved.size(), natl::Size(5));
        moved = natl::move(moved);
        ts.assertEqual(moved.size(), natl::Size(5));
        tags = natl::move(moved);
        ts.assertTrue(moved.empty());
        ts.assertTrue(tags.contains<StorageTag<7>>());

        natl::Xorshift64 rng(23);
        natl::Array<natl::Bool, 32> expected {};
        storage_type randomized;
        for (natl::Size i = 0; i < 100'000; ++i) {
            const auto index = rng.random() % 32;
            const natl::Bool add = (rng.random() % 2) != 0;
            [&]<natl::Size... I>(natl::IndexSequence<I...>) {
                auto mutate = [&]<natl::Size J>() {
                    if (index != J) {
                        return;
                    }
                    if (add) {
                        ts.assertEqual(randomized.add<StorageTag<J>>(), !expected[J]);
                        expected[J] = true;
                    } else {
                        ts.assertEqual(randomized.remove<StorageTag<J>>(), natl::Bool(expected[J]));
                        expected[J] = false;
                    }
                };
                (mutate.template operator()<I>(), ...);
                ts.assertEqual(randomized.size(), countBits(expected));
                ts.assertTrue(((randomized.contains<StorageTag<I>>() == expected[I]) && ...));
            }(natl::MakeIndexSequence<32> {});
        }
    }
    NATL_REGISTER_TEST(randomizedTagStorageTest);
    static void bitmapQueryMaskTest(test_suite_type& ts) noexcept {
        if constexpr (requires { typename storage_type::query_mask; }) {
            storage_type tags;
            typename storage_type::query_mask mask {};
            mask.require(1);
            mask.require(65);
            mask.exclude(128);
            ts.assertFalse(tags.matches(mask));
            tags.addId(1);
            tags.addId(65);
            ts.assertTrue(tags.matches(mask));
            tags.addId(128);
            ts.assertFalse(tags.matches(mask));
            tags.removeId(128);
            ts.assertTrue(tags.matches(mask));
            mask.exclude(0);
            ts.assertTrue(tags.matches(mask));
            mask.require(0);
            ts.assertFalse(tags.matches(mask));
            typename storage_type::query_mask absent {};
            absent.exclude(0);
            ts.assertTrue(tags.matches(absent));
            absent.require(static_cast<typename storage_type::tag_id>(storage_type::capacity + 1));
            ts.assertFalse(tags.matches(absent));
        }
    }
    NATL_REGISTER_TEST(bitmapQueryMaskTest);
    static void rawIdsAndCapacityTest(test_suite_type& ts) noexcept {
        storage_type tags;
        ts.assertFalse(tags.addId(0));
        ts.assertFalse(tags.containsId(0));
        ts.assertFalse(tags.removeId(0));
        for (auto id : natl::Array<natl::Size, 8> {1, 63, 64, 65, 127, 128, 129, 256}) {
            ts.assertTrue(tags.addId(static_cast<typename storage_type::tag_id>(id)));
        }
        ts.assertEqual(tags.size(), natl::Size(8));
        if constexpr (requires { storage_type::capacity; }) {
            ts.assertFalse(tags.addId(257));
            ts.assertFalse(tags.containsId(257));
            ts.assertFalse(tags.removeId(257));
        }
        storage_type other;
        other.addId(63);
        other.addId(2);
        tags.unite(other);
        ts.assertEqual(tags.size(), natl::Size(9));
        ts.assertTrue(tags.containsId(2));
        ts.assertTrue(tags.containsId(256));
        ts.assertTrue(tags.removeId(64));
        ts.assertTrue(tags.containsId(63));
        ts.assertTrue(tags.containsId(65));
    }
    NATL_REGISTER_TEST(rawIdsAndCapacityTest);
    static void overlappingUnionTest(test_suite_type& ts) noexcept {
        natl::Xorshift64 rng(59);
        for (natl::Size trial = 0; trial < 512; ++trial) {
            storage_type a, b;
            natl::Array<natl::Bool, 64> expected {}, originalB {};
            for (natl::Size i = 0; i < 64; ++i) {
                if ((rng.random() % 3) == 0) {
                    a.addId(i + 1);
                    expected[i] = true;
                }
                if ((rng.random() % 3) == 0) {
                    b.addId(i + 1);
                    expected[i] = true;
                    originalB[i] = true;
                }
            }
            a.unite(b);
            ts.assertEqual(a.size(), countBits(expected));
            ts.assertEqual(b.size(), countBits(originalB));
            for (natl::Size i = 0; i < 64; ++i) {
                ts.assertEqual(a.containsId(i + 1), natl::Bool(expected[i]));
                ts.assertEqual(b.containsId(i + 1), natl::Bool(originalB[i]));
            }
            a.unite(b);
            ts.assertEqual(a.size(), countBits(expected));
            for (natl::Size i = 0; i < 64; ++i) {
                a.removeId(i + 1);
            }
            ts.assertTrue(a.empty());
            a.unite(b);
            ts.assertEqual(a.size(), b.size());
        }
    }
    NATL_REGISTER_TEST(overlappingUnionTest);
};
struct TagRegistryTestSuite : public natl::TestSuite<TagRegistryTestSuite> {};
template<typename test_suite_type> struct TagRegistryTestSuiteTests {
    struct FirstDomain;
    struct SecondDomain;
    struct AdapterDomain;
    struct FixedRegistry {
        using tag_id = natl::ui16;
        template<typename Key> static constexpr tag_id find() noexcept { return Key::value + 63; }
        template<typename Key> static constexpr tag_id getOrAdd() noexcept { return find<Key>(); }
    };
    static void keyDomainTest(test_suite_type& ts) noexcept {
        using R1 = euclase::GlobalTagRegistry<natl::ui8, FirstDomain, 2>;
        using R2 = euclase::GlobalTagRegistry<natl::ui8, SecondDomain, 2>;
        euclase::IdTags<R1> first;
        euclase::BitmapTags<2, R2> second;
        ts.assertFalse(first.template contains<StorageTag<0>>());
        ts.assertEqual(R1::size(), natl::ui8(0));
        ts.assertTrue(first.template add<StorageTag<0>>());
        ts.assertTrue(first.template add<StorageTag<1>>());
        ts.assertFalse(first.template add<StorageTag<2>>());
        ts.assertTrue(first.template remove<StorageTag<0>>());
        ts.assertFalse(first.template add<StorageTag<2>>());
        ts.assertEqual(R2::size(), natl::ui8(0));
        ts.assertTrue(second.template add<StorageTag<2>>());
        ts.assertTrue(second.containsId(1));
        ts.assertFalse(second.template contains<StorageTag<0>>());
    }
    NATL_REGISTER_TEST(keyDomainTest);
    static void customRegistryTest(test_suite_type& ts) noexcept {
        euclase::IdTags<FixedRegistry, 2> ids;
        euclase::BitmapTags<64, FixedRegistry> bits;
        ts.assertTrue(ids.template add<StorageTag<1>>());
        ts.assertTrue(ids.containsId(64));
        ts.assertTrue(ids.template add<StorageTag<2>>());
        ts.assertTrue(ids.containsId(65));
        ts.assertTrue(bits.template add<StorageTag<1>>());
        ts.assertFalse(bits.template add<StorageTag<2>>());
        ts.assertTrue(bits.containsId(64));
        ts.assertFalse(bits.containsId(65));
        using Registry =
            euclase::ComponentTagRegistry<euclase::HashMapInstanceComponentRegistry<euclase::ComponentId16>,
                AdapterDomain>;
        euclase::IdTags<Registry> a;
        euclase::BitmapTags<64, Registry> b;
        ts.assertFalse(a.template contains<StorageTag<0>>());
        ts.assertTrue(a.template add<StorageTag<0>>());
        ts.assertTrue(b.template add<StorageTag<0>>());
        ts.assertTrue(a.containsId(1));
        ts.assertTrue(b.containsId(1));
        ts.assertTrue(b.template add<StorageTag<1>>());
        ts.assertFalse(a.template contains<StorageTag<1>>());
        ts.assertTrue(a.template add<StorageTag<1>>());
        ts.assertTrue(a.containsId(2));
    }
    NATL_REGISTER_TEST(customRegistryTest);
};
NATL_REGISTER_TESTS(TagRegistryTestSuite, TagRegistryTestSuiteTests);

NATL_REGISTER_TESTS(TagsStorageTestSuite, TagsStorageTestSuiteTests);
NATL_REGISTER_TESTS(BitmapTagsStorageTestSuite, TagsStorageTestSuiteTests);

NATL_TESTS_MAIN();
