#pragma once

#include "ecs.h"
#include "entity.h"
namespace euclase {
    enum struct TraversalOrder {
        depthFirst,
        breadthFirst,
        preOrder,
        postOrder,
    };
    template<typename EntityId, natl::Size vSmallBuffer, typename Alloc = natl::DefaultAllocator,
        auto vTag =
            []() {
            }>
        requires(vSmallBuffer > 1 && natl::IsAllocatorC<Alloc>)
    struct HierarchyNode {
    public:
        using entity_id = EntityId;
        using alloc = Alloc;
        using dyn_array = natl::SmallDynArray<EntityId, vSmallBuffer, Alloc>;

        constexpr static natl::Size smallBuffer = vSmallBuffer;
        constexpr static auto tag = vTag;

    public:
        entity_id mParent = entity_id::invalid();
        dyn_array mChildren;
    };
    template<typename Type> constexpr inline natl::Bool IsHierarchyNode = false;

    template<typename EntityId, natl::Size vSmallBuffer, typename Alloc, auto vTag>
    constexpr inline natl::Bool IsHierarchyNode<HierarchyNode<EntityId, vSmallBuffer, Alloc, vTag>> = true;
    template<typename Type> struct IsHierarchyNodeV : natl::BoolConstant<IsHierarchyNode<Type>> {};
    template<typename Type>
    concept IsHierarchyNodeC = IsHierarchyNode<Type>;
    template<typename Node, typename ECS>
        requires(IsHierarchyNodeC<Node> && IsEcsC<ECS>)
    struct Hierarchy {
    public:
        using node = Node;
        using ecs_type = ECS;
        using dyn_array = typename node::dyn_array;
        using entity_id = typename node::entity_id;

    public:
        ECS* mEcs;

    public:
        explicit Hierarchy(ECS* ecs) noexcept : mEcs(ecs) {}

    public:
        natl::Bool setParent(entity_id entity, entity_id parent) noexcept {
            Node* entityNode = getNode(entity);
            if (!entityNode) {
                return false;
            }

            if (!canSetParent(entity, parent)) {
                return false;
            }

            const entity_id oldParent = entityNode->mParent;
            if (oldParent == parent) {
                return true;
            }

            Node* oldParentNode = getNode(oldParent);
            Node* newParentNode = getNode(parent);
            natl::Size oldIndex = 0;

            if (oldParent != entity_id::invalid()) {
                if (!oldParentNode) {
                    return false;
                }
                oldIndex = findChildIndex(oldParentNode, entity);
                if (oldIndex == oldParentNode->mChildren.size()) {
                    return false;
                }
            }

            if (newParentNode) {
                if (findChildIndex(newParentNode, entity) != newParentNode->mChildren.size()) {
                    return false;
                }
                newParentNode->mChildren.pushBack(entity);
            }

            if (oldParentNode) {
                eraseChildAt(oldParentNode, oldIndex);
            }

            entityNode->mParent = parent;
            return true;
        }
        natl::Option<entity_id> getParent(entity_id entity) noexcept {
            Node* entityNode = getNode(entity);
            if (!entityNode || entityNode->mParent == entity_id::invalid()) {
                return {};
            }
            return natl::Option<entity_id> {entityNode->mParent};
        }
        natl::Bool hasParent(entity_id entity) noexcept {
            Node* entityNode = getNode(entity);
            return entityNode && entityNode->mParent != entity_id::invalid();
        }
        natl::Bool canSetParent(entity_id entity, entity_id parent) noexcept {
            if (!getNode(entity)) {
                return false;
            }
            if (parent == entity_id::invalid()) {
                return true;
            }
            if (entity == parent || !getNode(parent)) {
                return false;
            }
            return !isAncestor(entity, parent);
        }
        natl::Bool detach(entity_id entity) noexcept { return setParent(entity, entity_id::invalid()); }
        natl::Bool addChild(entity_id parent, entity_id child) noexcept {
            if (!getNode(parent)) {
                return false;
            }
            return setParent(child, parent);
        }
        natl::Bool removeChild(entity_id parent, entity_id child) noexcept {
            if (!isChildOf(child, parent)) {
                return false;
            }
            return detach(child);
        }
        natl::Size detachChildren(entity_id entity) noexcept {
            Node* entityNode = getNode(entity);
            if (!entityNode) {
                return 0;
            }

            natl::Size count = 0;
            while (entityNode->mChildren.size() > 0) {
                const entity_id child = entityNode->mChildren[entityNode->mChildren.size() - 1];
                if (!detach(child)) {
                    break;
                }
                ++count;
            }
            return count;
        }
        natl::Option<entity_id> getChild(entity_id entity, natl::Size index) noexcept {
            Node* entityNode = getNode(entity);
            if (!entityNode || index >= entityNode->mChildren.size()) {
                return {};
            }
            return natl::Option<entity_id> {entityNode->mChildren[index]};
        }
        natl::Option<natl::Size> getChildIndex(entity_id entity) noexcept {
            Node* entityNode = getNode(entity);
            if (!entityNode) {
                return {};
            }

            Node* parentNode = getNode(entityNode->mParent);
            if (!parentNode) {
                return {};
            }

            const natl::Size index = findChildIndex(parentNode, entity);
            if (index == parentNode->mChildren.size()) {
                return {};
            }
            return natl::Option<natl::Size> {index};
        }
        natl::Option<entity_id> getFirstChild(entity_id entity) noexcept { return getChild(entity, 0); }
        natl::Option<entity_id> getLastChild(entity_id entity) noexcept {
            const natl::Size count = getChildCount(entity);
            if (count == 0) {
                return {};
            }
            return getChild(entity, count - 1);
        }
        dyn_array getChildren(entity_id entity) noexcept {
            Node* entityNode = getNode(entity);
            if (!entityNode) {
                return {};
            }
            return entityNode->mChildren;
        }
        natl::Size getChildCount(entity_id entity) noexcept {
            Node* entityNode = getNode(entity);
            if (!entityNode) {
                return 0;
            }
            return entityNode->mChildren.size();
        }
        natl::Bool hasChildren(entity_id entity) noexcept { return getChildCount(entity) > 0; }
        dyn_array getSiblings(entity_id entity) noexcept {
            dyn_array siblings;
            forEachSibling(entity, [&](entity_id sibling) { siblings.pushBack(sibling); });
            return siblings;
        }
        natl::Size getSiblingCount(entity_id entity) noexcept {
            Node* entityNode = getNode(entity);
            if (!entityNode) {
                return 0;
            }

            Node* parentNode = getNode(entityNode->mParent);
            if (!parentNode) {
                return 0;
            }

            const natl::Size count = parentNode->mChildren.size();
            if (count == 0) {
                return 0;
            }
            return count - 1;
        }
        natl::Bool hasSiblings(entity_id entity) noexcept { return getSiblingCount(entity) > 0; }
        natl::Option<entity_id> getNextSibling(entity_id entity) noexcept {
            Node* entityNode = getNode(entity);
            if (!entityNode) {
                return {};
            }

            Node* parentNode = getNode(entityNode->mParent);
            if (!parentNode) {
                return {};
            }

            const natl::Size index = findChildIndex(parentNode, entity);
            if (index >= parentNode->mChildren.size() || index + 1 >= parentNode->mChildren.size()) {
                return {};
            }
            return natl::Option<entity_id> {parentNode->mChildren[index + 1]};
        }
        natl::Option<entity_id> getPreviousSibling(entity_id entity) noexcept {
            Node* entityNode = getNode(entity);
            if (!entityNode) {
                return {};
            }

            Node* parentNode = getNode(entityNode->mParent);
            if (!parentNode) {
                return {};
            }

            const natl::Size index = findChildIndex(parentNode, entity);
            if (index == 0 || index >= parentNode->mChildren.size()) {
                return {};
            }
            return natl::Option<entity_id> {parentNode->mChildren[index - 1]};
        }
        natl::Bool setSiblingIndex(entity_id entity, natl::Size index) noexcept {
            Node* entityNode = getNode(entity);
            if (!entityNode) {
                return false;
            }

            Node* parentNode = getNode(entityNode->mParent);
            if (!parentNode) {
                return false;
            }

            auto& children = parentNode->mChildren;
            if (index >= children.size()) {
                return false;
            }

            const natl::Size oldIndex = findChildIndex(parentNode, entity);
            if (oldIndex >= children.size()) {
                return false;
            }

            if (oldIndex < index) {
                for (natl::Size i = oldIndex; i < index; ++i) {
                    children[i] = children[i + 1];
                }
            } else {
                for (natl::Size i = oldIndex; i > index; --i) {
                    children[i] = children[i - 1];
                }
            }
            children[index] = entity;
            return true;
        }
        entity_id getRoot(entity_id entity) noexcept {
            while (Node* entityNode = getNode(entity)) {
                if (entityNode->mParent == entity_id::invalid()) {
                    return entity;
                }
                entity = entityNode->mParent;
            }
            return entity_id::invalid();
        }
        natl::Size getDepth(entity_id entity) noexcept {
            return forEachAncestor(entity, [](entity_id) {});
        }
        natl::Size getHeight(entity_id entity) noexcept {
            natl::Size height = 0;
            forEachChild(entity, [&](entity_id child) {
                const natl::Size childHeight = getHeight(child) + 1;
                if (childHeight > height) {
                    height = childHeight;
                }
            });
            return height;
        }
        natl::Size getDescendantCount(entity_id entity) noexcept {
            return forEachDescendant(entity, [](entity_id) {});
        }
        natl::Size getAncestorCount(entity_id entity) noexcept { return getDepth(entity); }
        natl::Size getRootCount() noexcept {
            return forEachRoot([](entity_id) {});
        }
        natl::Bool isRoot(entity_id entity) noexcept {
            Node* entityNode = getNode(entity);
            return entityNode && entityNode->mParent == entity_id::invalid();
        }
        natl::Bool isLeaf(entity_id entity) noexcept {
            Node* entityNode = getNode(entity);
            return entityNode && entityNode->mChildren.size() == 0;
        }
        natl::Bool isAncestor(entity_id ancestor, entity_id entity) noexcept {
            if (ancestor == entity || !getNode(ancestor)) {
                return false;
            }
            while (Node* entityNode = getNode(entity)) {
                entity = entityNode->mParent;
                if (entity == ancestor) {
                    return true;
                }
                if (entity == entity_id::invalid()) {
                    break;
                }
            }
            return false;
        }
        natl::Bool isDescendant(entity_id descendant, entity_id entity) noexcept {
            return isAncestor(entity, descendant);
        }
        natl::Bool isChildOf(entity_id child, entity_id parent) noexcept {
            if (!getNode(parent)) {
                return false;
            }
            Node* childNode = getNode(child);
            return childNode && childNode->mParent == parent;
        }
        natl::Bool isParentOf(entity_id parent, entity_id child) noexcept { return isChildOf(child, parent); }
        natl::Bool isSiblingOf(entity_id entity, entity_id other) noexcept {
            if (entity == other) {
                return false;
            }

            Node* entityNode = getNode(entity);
            Node* otherNode = getNode(other);
            if (!entityNode || !otherNode) {
                return false;
            }
            return entityNode->mParent != entity_id::invalid() && entityNode->mParent == otherNode->mParent;
        }

        template<typename Functor> natl::Size forEachRoot(Functor&& func) noexcept {
            if (!mEcs) {
                return 0;
            }

            natl::Size count = 0;
            mEcs->template queryForEach<WriteComponent<Node>>([&](entity_id entity, Node& node) {
                if (node.mParent == entity_id::invalid()) {
                    func(entity);
                    ++count;
                }
            });
            return count;
        }
        template<typename Functor> natl::Size forEachChild(entity_id entity, Functor&& func) noexcept {
            Node* entityNode = getNode(entity);
            if (!entityNode) {
                return 0;
            }

            natl::Size count = 0;
            for (const entity_id child : entityNode->mChildren) {
                func(child);
                ++count;
            }
            return count;
        }
        template<typename Functor> natl::Size forEachSibling(entity_id entity, Functor&& func) noexcept {
            Node* entityNode = getNode(entity);
            if (!entityNode) {
                return 0;
            }

            Node* parentNode = getNode(entityNode->mParent);
            if (!parentNode) {
                return 0;
            }

            natl::Size count = 0;
            for (const entity_id sibling : parentNode->mChildren) {
                if (sibling != entity) {
                    func(sibling);
                    ++count;
                }
            }
            return count;
        }
        template<typename Functor> natl::Size forEachAncestor(entity_id entity, Functor&& func) noexcept {
            Node* entityNode = getNode(entity);
            if (!entityNode) {
                return 0;
            }

            natl::Size count = 0;
            entity_id parent = entityNode->mParent;
            while (Node* parentNode = getNode(parent)) {
                func(parent);
                ++count;
                parent = parentNode->mParent;
            }
            return count;
        }
        template<typename Functor> natl::Size forEachDescendant(entity_id entity, Functor&& func) noexcept {
            natl::Size count = 0;
            forEachChild(entity, [&](entity_id child) { count += forEachPreOrder(child, func); });
            return count;
        }

        template<typename Functor>
        natl::Size forEach(entity_id root, TraversalOrder traversal, Functor&& func) noexcept {
            switch (traversal) {
                case TraversalOrder::depthFirst: {
                    return forEachDepthFirst(root, func);
                }
                case TraversalOrder::breadthFirst: {
                    return forEachBreadthFirst(root, func);
                }
                case TraversalOrder::preOrder: {
                    return forEachPreOrder(root, func);
                }
                case TraversalOrder::postOrder: {
                    return forEachPostOrder(root, func);
                }
            }
            return 0;
        }
        template<typename Functor> natl::Size forEachDepthFirst(entity_id root, Functor&& func) noexcept {
            return forEachPreOrder(root, func);
        }
        template<typename Functor> natl::Size forEachBreadthFirst(entity_id root, Functor&& func) noexcept {
            if (!getNode(root)) {
                return 0;
            }

            dyn_array queue;
            queue.pushBack(root);
            natl::Size index = 0;
            natl::Size count = 0;

            while (index < queue.size()) {
                const entity_id entity = queue[index++];
                Node* entityNode = getNode(entity);
                if (!entityNode) {
                    continue;
                }
                func(entity);
                ++count;

                for (const entity_id child : entityNode->mChildren) {
                    queue.pushBack(child);
                }
            }
            return count;
        }
        template<typename Functor> natl::Size forEachPreOrder(entity_id root, Functor&& func) noexcept {
            Node* rootNode = getNode(root);
            if (!rootNode) {
                return 0;
            }

            func(root);
            natl::Size count = 1;
            for (const entity_id child : rootNode->mChildren) {
                count += forEachPreOrder(child, func);
            }
            return count;
        }
        template<typename Functor> natl::Size forEachPostOrder(entity_id root, Functor&& func) noexcept {
            Node* rootNode = getNode(root);
            if (!rootNode) {
                return 0;
            }

            natl::Size count = 1;
            for (const entity_id child : rootNode->mChildren) {
                count += forEachPostOrder(child, func);
            }
            func(root);
            return count;
        }

    private:
        Node* getNode(entity_id entity) noexcept {
            if (!mEcs || entity == entity_id::invalid()) {
                return nullptr;
            }
            natl::OptionPtr<Node> nodePtr = mEcs->template getComponent<Node>(entity);
            if (!nodePtr) {
                return nullptr;
            }
            return nodePtr.getPtr();
        }
        static natl::Size findChildIndex(const Node* parentNode, entity_id child) noexcept {
            const auto& children = parentNode->mChildren;
            for (natl::Size i = 0; i < children.size(); ++i) {
                if (children[i] == child) {
                    return i;
                }
            }
            return children.size();
        }
        static void eraseChildAt(Node* parentNode, natl::Size index) noexcept {
            auto& children = parentNode->mChildren;
            for (natl::Size i = index + 1; i < children.size(); ++i) {
                children[i - 1] = children[i];
            }
            children.popBack();
        }
    };
} // namespace euclase
