//@file_not_module

//@begin_non_modules
// natl
#define NATL_DISABLE_CONSTEXPR_TESTS
#include <natl/util/testMacros.h>
//@end_non_modules

// std
#include <initializer_list>

// natl
#include <natl/util/test.h>

// euclase
#include <euclase/hashEcs.h>
#include <euclase/hierarchy.h>

// own
#include "ecsTests.h"
template<typename Ecs> struct EcsTestSuite : public natl::TestSuite<EcsTestSuite<Ecs>> {
    using ecs_type = Ecs;
};
template<typename test_suite_type> struct HierarchyTestSuiteTests {
    using ecs_type = typename test_suite_type::ecs_type;
    using entity_id = typename ecs_type::entity_id;
    using node_type = euclase::HierarchyNode<entity_id, 4, natl::DefaultAllocator, 0>;
    using hierarchy_type = euclase::Hierarchy<node_type, ecs_type>;
    using dyn_array = typename node_type::dyn_array;
    using traversal_order = euclase::TraversalOrder;
    using alternate_node = euclase::HierarchyNode<entity_id, 4, natl::DefaultAllocator, 1>;
    using alternate_hierarchy = euclase::Hierarchy<alternate_node, ecs_type>;
    template<typename TestSuite>
    constexpr static void initializeTestEcs(TestSuite& ts, typename TestSuite::ecs_type& ecs) noexcept {
        ts.assertTrue(ecs.template registerComponent<node_type>());
        ts.assertTrue(ecs.template registerComponent<alternate_node>());
    }
    static entity_id createNode(test_suite_type& ts, ecs_type& ecs) noexcept {
        entity_id entity = ecs.createEntity();
        ts.assertTrue(ecs.template addComponent<node_type>(entity).hasValue());
        return entity;
    }
    template<typename Type>
    static void assertOption(test_suite_type& ts, const natl::Option<Type>& option, Type expected) noexcept {
        ts.assertTrue(option.hasValue());
        if (option.hasValue()) {
            ts.assertTrue(option.value() == expected);
        }
    }
    static void assertSequence(
        test_suite_type& ts, const dyn_array& actual, std::initializer_list<entity_id> expected) noexcept {
        ts.assertEqual(actual.size(), natl::Size(expected.size()));
        if (actual.size() != expected.size()) {
            return;
        }
        natl::Size index = 0;
        for (entity_id entity : expected) {
            ts.assertTrue(actual[index] == entity);
            ++index;
        }
    }
    template<typename Iterate>
    static void assertIteration(
        test_suite_type& ts, Iterate&& iterate, std::initializer_list<entity_id> expected) noexcept {
        dyn_array actual;
        auto functor = [&](entity_id entity) noexcept {
            actual.pushBack(entity);
        };
        const natl::Size count = iterate(functor);
        ts.assertEqual(count, natl::Size(expected.size()));
        assertSequence(ts, actual, expected);
    }
    static void initialStateTest(test_suite_type& ts) noexcept {
        ecs_type ecs;
        initializeTestEcs<test_suite_type>(ts, ecs);
        hierarchy_type hierarchy(&ecs);
        ts.assertTrue(hierarchy.mEcs == &ecs);
        ts.assertEqual(hierarchy.getRootCount(), natl::Size(0));
        entity_id root = createNode(ts, ecs);
        ts.assertTrue(hierarchy.isRoot(root));
        ts.assertTrue(hierarchy.isLeaf(root));
        ts.assertFalse(hierarchy.hasParent(root));
        ts.assertFalse(hierarchy.hasChildren(root));
        ts.assertFalse(hierarchy.hasSiblings(root));
        ts.assertFalse(hierarchy.getParent(root).hasValue());
        ts.assertFalse(hierarchy.getChild(root, 0).hasValue());
        ts.assertFalse(hierarchy.getChildIndex(root).hasValue());
        ts.assertFalse(hierarchy.getFirstChild(root).hasValue());
        ts.assertFalse(hierarchy.getLastChild(root).hasValue());
        ts.assertFalse(hierarchy.getNextSibling(root).hasValue());
        ts.assertFalse(hierarchy.getPreviousSibling(root).hasValue());
        ts.assertEqual(hierarchy.getChildCount(root), natl::Size(0));
        ts.assertEqual(hierarchy.getSiblingCount(root), natl::Size(0));
        ts.assertEqual(hierarchy.getDepth(root), natl::Size(0));
        ts.assertEqual(hierarchy.getHeight(root), natl::Size(0));
        ts.assertEqual(hierarchy.getAncestorCount(root), natl::Size(0));
        ts.assertEqual(hierarchy.getDescendantCount(root), natl::Size(0));
        ts.assertTrue(hierarchy.getRoot(root) == root);
        ts.assertEqual(hierarchy.getRootCount(), natl::Size(1));
        ts.assertFalse(hierarchy.setSiblingIndex(root, 0));
        ts.assertTrue(hierarchy.detach(root));
        ts.assertEqual(hierarchy.detachChildren(root), natl::Size(0));
        assertSequence(ts, hierarchy.getChildren(root), {});
        assertSequence(ts, hierarchy.getSiblings(root), {});
    }
    NATL_REGISTER_TEST(initialStateTest);
    static void parentAndReparentTest(test_suite_type& ts) noexcept {
        ecs_type ecs;
        initializeTestEcs<test_suite_type>(ts, ecs);
        hierarchy_type hierarchy(&ecs);
        entity_id a = createNode(ts, ecs);
        entity_id b = createNode(ts, ecs);
        entity_id child = createNode(ts, ecs);
        entity_id grandchild = createNode(ts, ecs);
        ts.assertTrue(hierarchy.canSetParent(child, a));
        ts.assertTrue(hierarchy.setParent(child, a));
        ts.assertTrue(hierarchy.addChild(child, grandchild));
        ts.assertTrue(hierarchy.setParent(child, a));
        ts.assertTrue(hierarchy.addChild(a, child));
        ts.assertTrue(hierarchy.hasParent(child));
        ts.assertTrue(hierarchy.hasChildren(a));
        ts.assertFalse(hierarchy.isRoot(child));
        ts.assertFalse(hierarchy.isLeaf(a));
        assertOption(ts, hierarchy.getParent(child), a);
        assertSequence(ts, hierarchy.getChildren(a), {child});
        ts.assertTrue(hierarchy.isChildOf(child, a));
        ts.assertTrue(hierarchy.isParentOf(a, child));
        ts.assertFalse(hierarchy.isChildOf(grandchild, a));
        ts.assertFalse(hierarchy.removeChild(b, child));
        ts.assertTrue(hierarchy.setParent(child, b));
        assertOption(ts, hierarchy.getParent(child), b);
        assertOption(ts, hierarchy.getParent(grandchild), child);
        assertSequence(ts, hierarchy.getChildren(a), {});
        assertSequence(ts, hierarchy.getChildren(b), {child});
        ts.assertTrue(hierarchy.isLeaf(a));
        ts.assertTrue(hierarchy.getRoot(grandchild) == b);
        ts.assertTrue(hierarchy.removeChild(b, child));
        ts.assertFalse(hierarchy.removeChild(b, child));
        ts.assertTrue(hierarchy.isRoot(child));
        ts.assertFalse(hierarchy.hasParent(child));
        ts.assertTrue(hierarchy.getRoot(grandchild) == child);
        ts.assertTrue(hierarchy.addChild(a, child));
        ts.assertTrue(hierarchy.detach(child));
        ts.assertEqual(hierarchy.getChildCount(a), natl::Size(0));
        ts.assertEqual(hierarchy.getRootCount(), natl::Size(3));
        ts.assertTrue(ecs.isEntityAlive(child));
        ts.assertTrue(ecs.isEntityAlive(grandchild));
    }
    NATL_REGISTER_TEST(parentAndReparentTest);
    static void cyclePreventionTest(test_suite_type& ts) noexcept {
        ecs_type ecs;
        initializeTestEcs<test_suite_type>(ts, ecs);
        hierarchy_type hierarchy(&ecs);
        entity_id a = createNode(ts, ecs);
        entity_id b = createNode(ts, ecs);
        entity_id c = createNode(ts, ecs);
        ts.assertTrue(hierarchy.addChild(a, b));
        ts.assertTrue(hierarchy.addChild(b, c));
        ts.assertFalse(hierarchy.canSetParent(a, a));
        ts.assertFalse(hierarchy.setParent(a, a));
        ts.assertFalse(hierarchy.canSetParent(a, b));
        ts.assertFalse(hierarchy.setParent(a, b));
        ts.assertFalse(hierarchy.canSetParent(a, c));
        ts.assertFalse(hierarchy.setParent(a, c));
        ts.assertFalse(hierarchy.addChild(c, b));
        ts.assertTrue(hierarchy.isRoot(a));
        assertOption(ts, hierarchy.getParent(b), a);
        assertOption(ts, hierarchy.getParent(c), b);
        assertSequence(ts, hierarchy.getChildren(a), {b});
        assertSequence(ts, hierarchy.getChildren(b), {c});
        assertSequence(ts, hierarchy.getChildren(c), {});
        ts.assertTrue(hierarchy.canSetParent(c, a));
        ts.assertTrue(hierarchy.setParent(c, a));
        assertSequence(ts, hierarchy.getChildren(a), {b, c});
        ts.assertTrue(hierarchy.canSetParent(c, entity_id::invalid()));
        ts.assertTrue(hierarchy.setParent(c, entity_id::invalid()));
        ts.assertTrue(hierarchy.isRoot(c));
    }
    NATL_REGISTER_TEST(cyclePreventionTest);
    static void childAndSiblingOrderTest(test_suite_type& ts) noexcept {
        ecs_type ecs;
        initializeTestEcs<test_suite_type>(ts, ecs);
        hierarchy_type hierarchy(&ecs);
        entity_id root = createNode(ts, ecs);
        entity_id otherRoot = createNode(ts, ecs);
        entity_id a = createNode(ts, ecs);
        entity_id b = createNode(ts, ecs);
        entity_id c = createNode(ts, ecs);
        ts.assertTrue(hierarchy.addChild(root, a));
        ts.assertTrue(hierarchy.addChild(root, b));
        ts.assertTrue(hierarchy.addChild(root, c));
        ts.assertEqual(hierarchy.getChildCount(root), natl::Size(3));
        assertOption(ts, hierarchy.getChild(root, 1), b);
        ts.assertFalse(hierarchy.getChild(root, 3).hasValue());
        assertOption(ts, hierarchy.getFirstChild(root), a);
        assertOption(ts, hierarchy.getLastChild(root), c);
        assertOption(ts, hierarchy.getChildIndex(b), natl::Size(1));
        assertSequence(ts, hierarchy.getChildren(root), {a, b, c});
        assertSequence(ts, hierarchy.getSiblings(b), {a, c});
        ts.assertEqual(hierarchy.getSiblingCount(b), natl::Size(2));
        ts.assertTrue(hierarchy.hasSiblings(b));
        ts.assertTrue(hierarchy.isSiblingOf(a, b));
        ts.assertFalse(hierarchy.isSiblingOf(a, a));
        ts.assertFalse(hierarchy.isSiblingOf(root, otherRoot));
        assertOption(ts, hierarchy.getNextSibling(a), b);
        assertOption(ts, hierarchy.getPreviousSibling(c), b);
        ts.assertFalse(hierarchy.getPreviousSibling(a).hasValue());
        ts.assertFalse(hierarchy.getNextSibling(c).hasValue());
        ts.assertTrue(hierarchy.setSiblingIndex(c, 0));
        assertSequence(ts, hierarchy.getChildren(root), {c, a, b});
        ts.assertTrue(hierarchy.setSiblingIndex(c, 2));
        assertSequence(ts, hierarchy.getChildren(root), {a, b, c});
        ts.assertTrue(hierarchy.setSiblingIndex(b, 1));
        ts.assertFalse(hierarchy.setSiblingIndex(b, 3));
        assertSequence(ts, hierarchy.getChildren(root), {a, b, c});
        ts.assertTrue(hierarchy.removeChild(root, b));
        assertSequence(ts, hierarchy.getChildren(root), {a, c});
        assertOption(ts, hierarchy.getChildIndex(c), natl::Size(1));
        ts.assertEqual(hierarchy.detachChildren(root), natl::Size(2));
        ts.assertEqual(hierarchy.detachChildren(root), natl::Size(0));
        ts.assertTrue(hierarchy.isRoot(a));
        ts.assertTrue(hierarchy.isRoot(c));
        ts.assertTrue(hierarchy.isLeaf(root));
        ts.assertEqual(hierarchy.getRootCount(), natl::Size(5));
    }
    NATL_REGISTER_TEST(childAndSiblingOrderTest);
    static void hierarchyQueriesTest(test_suite_type& ts) noexcept {
        ecs_type ecs;
        initializeTestEcs<test_suite_type>(ts, ecs);
        hierarchy_type hierarchy(&ecs);
        entity_id root = createNode(ts, ecs);
        entity_id a = createNode(ts, ecs);
        entity_id b = createNode(ts, ecs);
        entity_id c = createNode(ts, ecs);
        entity_id d = createNode(ts, ecs);
        entity_id unrelated = createNode(ts, ecs);
        ts.assertTrue(hierarchy.addChild(root, a));
        ts.assertTrue(hierarchy.addChild(root, b));
        ts.assertTrue(hierarchy.addChild(a, c));
        ts.assertTrue(hierarchy.addChild(c, d));
        ts.assertTrue(hierarchy.getRoot(d) == root);
        ts.assertEqual(hierarchy.getDepth(d), natl::Size(3));
        ts.assertEqual(hierarchy.getAncestorCount(d), natl::Size(3));
        ts.assertEqual(hierarchy.getHeight(root), natl::Size(3));
        ts.assertEqual(hierarchy.getHeight(a), natl::Size(2));
        ts.assertEqual(hierarchy.getHeight(b), natl::Size(0));
        ts.assertEqual(hierarchy.getDescendantCount(root), natl::Size(4));
        ts.assertEqual(hierarchy.getDescendantCount(a), natl::Size(2));
        ts.assertEqual(hierarchy.getDescendantCount(d), natl::Size(0));
        ts.assertTrue(hierarchy.isAncestor(root, d));
        ts.assertTrue(hierarchy.isAncestor(c, d));
        ts.assertFalse(hierarchy.isAncestor(a, a));
        ts.assertFalse(hierarchy.isAncestor(b, d));
        ts.assertFalse(hierarchy.isAncestor(unrelated, d));
        ts.assertTrue(hierarchy.isDescendant(d, root));
        ts.assertFalse(hierarchy.isDescendant(root, d));
        ts.assertFalse(hierarchy.isDescendant(d, d));
        ts.assertTrue(hierarchy.detach(a));
        ts.assertTrue(hierarchy.getRoot(d) == a);
        ts.assertEqual(hierarchy.getDepth(d), natl::Size(2));
        ts.assertEqual(hierarchy.getHeight(root), natl::Size(1));
        ts.assertEqual(hierarchy.getDescendantCount(root), natl::Size(1));
    }
    NATL_REGISTER_TEST(hierarchyQueriesTest);
    static void forEachRelationshipsTest(test_suite_type& ts) noexcept {
        ecs_type ecs;
        initializeTestEcs<test_suite_type>(ts, ecs);
        hierarchy_type hierarchy(&ecs);
        entity_id root = createNode(ts, ecs);
        entity_id otherRoot = createNode(ts, ecs);
        entity_id a = createNode(ts, ecs);
        entity_id b = createNode(ts, ecs);
        entity_id c = createNode(ts, ecs);
        entity_id plain = ecs.createEntity();
        ts.assertTrue(hierarchy.addChild(root, a));
        ts.assertTrue(hierarchy.addChild(root, b));
        ts.assertTrue(hierarchy.addChild(a, c));
        natl::Size rootVisits = 0;
        natl::Size otherRootVisits = 0;
        const natl::Size count = hierarchy.forEachRoot([&](entity_id entity) noexcept {
            ts.assertTrue(entity == root || entity == otherRoot);
            ts.assertFalse(entity == plain);
            if (entity == root) {
                ++rootVisits;
            }
            if (entity == otherRoot) {
                ++otherRootVisits;
            }
        });
        ts.assertEqual(count, natl::Size(2));
        ts.assertEqual(rootVisits, natl::Size(1));
        ts.assertEqual(otherRootVisits, natl::Size(1));
        ts.assertEqual(hierarchy.getRootCount(), natl::Size(2));
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEachChild(root, fn); }, {a, b});
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEachSibling(a, fn); }, {b});
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEachAncestor(c, fn); }, {a, root});
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEachDescendant(root, fn); }, {a, c, b});
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEachChild(c, fn); }, {});
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEachSibling(root, fn); }, {});
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEachAncestor(root, fn); }, {});
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEachDescendant(c, fn); }, {});
    }
    NATL_REGISTER_TEST(forEachRelationshipsTest);
    static void traversalOrderTest(test_suite_type& ts) noexcept {
        ecs_type ecs;
        initializeTestEcs<test_suite_type>(ts, ecs);
        hierarchy_type hierarchy(&ecs);
        entity_id root = createNode(ts, ecs);
        entity_id a = createNode(ts, ecs);
        entity_id b = createNode(ts, ecs);
        entity_id c = createNode(ts, ecs);
        entity_id d = createNode(ts, ecs);
        entity_id e = createNode(ts, ecs);
        ts.assertTrue(hierarchy.addChild(root, a));
        ts.assertTrue(hierarchy.addChild(root, b));
        ts.assertTrue(hierarchy.addChild(a, c));
        ts.assertTrue(hierarchy.addChild(a, d));
        ts.assertTrue(hierarchy.addChild(b, e));
        const std::initializer_list<entity_id> pre = {root, a, c, d, b, e};
        const std::initializer_list<entity_id> post = {c, d, a, e, b, root};
        const std::initializer_list<entity_id> breadth = {root, a, b, c, d, e};
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEachDepthFirst(root, fn); }, pre);
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEachPreOrder(root, fn); }, pre);
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEachPostOrder(root, fn); }, post);
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEachBreadthFirst(root, fn); }, breadth);
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEach(root, traversal_order::depthFirst, fn); }, pre);
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEach(root, traversal_order::preOrder, fn); }, pre);
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEach(root, traversal_order::postOrder, fn); }, post);
        assertIteration(
            ts, [&](auto& fn) { return hierarchy.forEach(root, traversal_order::breadthFirst, fn); }, breadth);
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEachPreOrder(a, fn); }, {a, c, d});
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEachPostOrder(e, fn); }, {e});
        assertIteration(ts, [&](auto& fn) { return hierarchy.forEachBreadthFirst(e, fn); }, {e});
        struct MoveOnlyFunctor {
            natl::Size& count;
            explicit MoveOnlyFunctor(natl::Size& n) noexcept : count(n) {}
            MoveOnlyFunctor(const MoveOnlyFunctor&) = delete;
            MoveOnlyFunctor(MoveOnlyFunctor&&) = default;
            void operator()(entity_id) noexcept { ++count; }
        };
        natl::Size visits = 0;
        ts.assertEqual(hierarchy.forEachPreOrder(root, MoveOnlyFunctor(visits)), natl::Size(6));
        ts.assertEqual(visits, natl::Size(6));
    }
    NATL_REGISTER_TEST(traversalOrderTest);
    static void invalidEntityTest(test_suite_type& ts) noexcept {
        ecs_type ecs;
        initializeTestEcs<test_suite_type>(ts, ecs);
        hierarchy_type hierarchy(&ecs);
        entity_id root = createNode(ts, ecs);
        entity_id plain = ecs.createEntity();
        for (entity_id missing : {entity_id::invalid(), plain}) {
            ts.assertFalse(hierarchy.setParent(missing, root));
            ts.assertFalse(hierarchy.canSetParent(missing, root));
            ts.assertFalse(hierarchy.addChild(missing, root));
            ts.assertFalse(hierarchy.addChild(root, missing));
            ts.assertFalse(hierarchy.removeChild(root, missing));
            ts.assertFalse(hierarchy.detach(missing));
            ts.assertFalse(hierarchy.hasParent(missing));
            ts.assertFalse(hierarchy.hasChildren(missing));
            ts.assertFalse(hierarchy.hasSiblings(missing));
            ts.assertFalse(hierarchy.isRoot(missing));
            ts.assertFalse(hierarchy.isLeaf(missing));
            ts.assertFalse(hierarchy.isAncestor(missing, root));
            ts.assertFalse(hierarchy.isAncestor(root, missing));
            ts.assertFalse(hierarchy.isDescendant(missing, root));
            ts.assertFalse(hierarchy.isChildOf(missing, root));
            ts.assertFalse(hierarchy.isParentOf(missing, root));
            ts.assertFalse(hierarchy.isSiblingOf(missing, root));
            ts.assertFalse(hierarchy.getParent(missing).hasValue());
            ts.assertFalse(hierarchy.getChild(missing, 0).hasValue());
            ts.assertFalse(hierarchy.getChildIndex(missing).hasValue());
            ts.assertFalse(hierarchy.getFirstChild(missing).hasValue());
            ts.assertFalse(hierarchy.getLastChild(missing).hasValue());
            ts.assertFalse(hierarchy.getNextSibling(missing).hasValue());
            ts.assertFalse(hierarchy.getPreviousSibling(missing).hasValue());
            ts.assertFalse(hierarchy.setSiblingIndex(missing, 0));
            ts.assertTrue(hierarchy.getRoot(missing) == entity_id::invalid());
            ts.assertEqual(hierarchy.getDepth(missing), natl::Size(0));
            ts.assertEqual(hierarchy.getHeight(missing), natl::Size(0));
            ts.assertEqual(hierarchy.getAncestorCount(missing), natl::Size(0));
            ts.assertEqual(hierarchy.getDescendantCount(missing), natl::Size(0));
            ts.assertEqual(hierarchy.getChildCount(missing), natl::Size(0));
            ts.assertEqual(hierarchy.getSiblingCount(missing), natl::Size(0));
            ts.assertEqual(hierarchy.detachChildren(missing), natl::Size(0));
            assertSequence(ts, hierarchy.getChildren(missing), {});
            assertSequence(ts, hierarchy.getSiblings(missing), {});
            natl::Size visits = 0;
            auto fn = [&](entity_id) noexcept {
                ++visits;
            };
            ts.assertEqual(hierarchy.forEachChild(missing, fn), natl::Size(0));
            ts.assertEqual(hierarchy.forEachSibling(missing, fn), natl::Size(0));
            ts.assertEqual(hierarchy.forEachAncestor(missing, fn), natl::Size(0));
            ts.assertEqual(hierarchy.forEachDescendant(missing, fn), natl::Size(0));
            ts.assertEqual(hierarchy.forEachDepthFirst(missing, fn), natl::Size(0));
            ts.assertEqual(hierarchy.forEachBreadthFirst(missing, fn), natl::Size(0));
            ts.assertEqual(hierarchy.forEachPreOrder(missing, fn), natl::Size(0));
            ts.assertEqual(hierarchy.forEachPostOrder(missing, fn), natl::Size(0));
            ts.assertEqual(visits, natl::Size(0));
        }
        ts.assertFalse(hierarchy.canSetParent(root, plain));
        ts.assertFalse(hierarchy.setParent(root, plain));
        ts.assertTrue(hierarchy.isRoot(root));
        ts.assertFalse(ecs.template hasComponent<node_type>(plain));
        ts.assertEqual(hierarchy.getRootCount(), natl::Size(1));
    }
    NATL_REGISTER_TEST(invalidEntityTest);
    static void sharedEcsAndTaggedHierarchyTest(test_suite_type& ts) noexcept {
        ecs_type ecs;
        initializeTestEcs<test_suite_type>(ts, ecs);
        hierarchy_type first(&ecs);
        hierarchy_type second(&ecs);
        alternate_hierarchy alternate(&ecs);
        entity_id a = createNode(ts, ecs);
        entity_id b = createNode(ts, ecs);
        ts.assertTrue(ecs.template addComponent<alternate_node>(a).hasValue());
        ts.assertTrue(ecs.template addComponent<alternate_node>(b).hasValue());
        ts.assertTrue(first.setParent(b, a));
        assertOption(ts, second.getParent(b), a);
        ts.assertTrue(alternate.setParent(a, b));
        assertOption(ts, alternate.getParent(a), b);
        ts.assertTrue(first.isRoot(a));
        ts.assertTrue(alternate.isRoot(b));
        auto aNode = ecs.template getComponent<node_type>(a);
        auto bNode = ecs.template getComponent<node_type>(b);
        ts.assertTrue(aNode.hasValue());
        ts.assertTrue(bNode.hasValue());
        if (aNode.hasValue() && bNode.hasValue()) {
            ts.assertTrue(bNode->mParent == a);
            assertSequence(ts, aNode->mChildren, {b});
        }
        ts.assertTrue(second.detach(b));
        ts.assertFalse(first.hasParent(b));
        assertSequence(ts, first.getChildren(a), {});
        assertOption(ts, alternate.getParent(a), b);
        ts.assertEqual(first.getRootCount(), natl::Size(2));
        ts.assertEqual(alternate.getRootCount(), natl::Size(1));
    }
    NATL_REGISTER_TEST(sharedEcsAndTaggedHierarchyTest);
    static void smallBufferAndReparentStressTest(test_suite_type& ts) noexcept {
        ecs_type ecs;
        initializeTestEcs<test_suite_type>(ts, ecs);
        hierarchy_type hierarchy(&ecs);
        entity_id a = createNode(ts, ecs);
        entity_id b = createNode(ts, ecs);
        constexpr natl::Size count = 128;
        dyn_array entities;
        for (natl::Size i = 0; i < count; ++i) {
            entity_id child = createNode(ts, ecs);
            entities.pushBack(child);
            ts.assertTrue(hierarchy.addChild(a, child));
        }
        ts.assertEqual(hierarchy.getChildCount(a), count);
        ts.assertEqual(hierarchy.getDescendantCount(a), count);
        ts.assertEqual(hierarchy.getRootCount(), natl::Size(2));
        for (natl::Size i = 0; i < count; ++i) {
            assertOption(ts, hierarchy.getChild(a, i), entities[i]);
            assertOption(ts, hierarchy.getChildIndex(entities[i]), i);
            assertOption(ts, hierarchy.getParent(entities[i]), a);
        }
        for (natl::Size i = 0; i < count; i += 2) {
            ts.assertTrue(hierarchy.setParent(entities[i], b));
        }
        ts.assertEqual(hierarchy.getChildCount(a), count / 2);
        ts.assertEqual(hierarchy.getChildCount(b), count / 2);
        for (natl::Size i = 0; i < count / 2; ++i) {
            assertOption(ts, hierarchy.getChild(a, i), entities[i * 2 + 1]);
            assertOption(ts, hierarchy.getChild(b, i), entities[i * 2]);
            assertOption(ts, hierarchy.getParent(entities[i * 2 + 1]), a);
            assertOption(ts, hierarchy.getParent(entities[i * 2]), b);
        }
        ts.assertEqual(hierarchy.detachChildren(a), count / 2);
        ts.assertEqual(hierarchy.detachChildren(b), count / 2);
        ts.assertEqual(hierarchy.getRootCount(), count + 2);
        for (entity_id child : entities) {
            ts.assertTrue(hierarchy.isRoot(child));
            ts.assertTrue(hierarchy.isLeaf(child));
            ts.assertTrue(ecs.isEntityAlive(child));
        }
        ts.assertTrue(hierarchy.isLeaf(a));
        ts.assertTrue(hierarchy.isLeaf(b));
    }
    NATL_REGISTER_TEST(smallBufferAndReparentStressTest);
};
using hash_ecs_type =
    euclase::Ecs<test::TestEntityRegistry, test::TestComponentRegistry, euclase::FlatHashEcsT<>::type>;
struct HierarchyTestSuite : test::EcsTestSuite<hash_ecs_type> {};
NATL_REGISTER_STD_TESTS(HierarchyTestSuite);

NATL_TESTS_MAIN();
