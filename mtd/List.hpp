#pragma once
#include <cstddef>
#include <memory>


namespace mtd
{
    template <typename T>
    struct ListBaseNode
    {
        ListBaseNode* m_next;
        ListBaseNode* m_prev;

        T& value();

        const T& value() const;
    };

    template <typename T>
    struct ListValueNode : ListBaseNode<T>
    {
        union
        {
            T m_value;
        };
    };

    template <typename T>
    T& ListBaseNode<T>::value()
    {
        return static_cast<ListValueNode<T>&>(*this).m_value;
    }

    template <typename T>
    const T& ListBaseNode<T>::value() const
    {
        return static_cast<ListValueNode<T> const&>(*this).m_value;
    }

    template <typename T , typename Alloc = std::allocator<T>>
    class List
    {
        using size_type = std::size_t;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using reference = T&;
        using const_reference = const T&;
        using ListNode = ListBaseNode<value_type>;
        using AllocNode = std::allocator_traits<Alloc>::template rebind_alloc<ListValueNode<T>>;
        ListNode m_dummy;
        size_type m_size{};
        [[no_unique_address]] Alloc m_alloc;

        ListNode* newNode()
        {
            AllocNode alloc_node{m_alloc};
            return std::allocator_traits<AllocNode>::allocate(alloc_node , 1);
        }

        void deleteNode(ListNode* node) noexcept
        {
            AllocNode alloc_node{m_alloc};
            std::allocator_traits<AllocNode>::deallocate(alloc_node , static_cast<ListValueNode<T>*>(node) , 1);
        }

    public:
        List()
            : List(Alloc()) {}

        explicit List(const Alloc& alloc) noexcept
            : m_alloc(alloc)
        {
            m_dummy.m_next = m_dummy.m_prev = &m_dummy;
        }

        explicit List(const size_type count , const Alloc& alloc = Alloc())
            : m_alloc(alloc)
        {
            m_size = count;
            auto prev = &m_dummy;
            for (size_type i = 0 ; i < count ; ++i) {
                auto next = newNode();
                prev->m_next = next;
                next->m_prev = prev;
                std::construct_at(&next->value());
                prev = next;
            }
            prev->m_next = &m_dummy;
            m_dummy.m_prev = prev;
        }

        List(const size_type count , const value_type& value , const Alloc& alloc = Alloc())
            : m_alloc(alloc)
        {
            m_size = count;
            auto prev = &m_dummy;
            for (size_type i = 0 ; i < count ; ++i) {
                auto next = newNode();
                prev->m_next = next;
                next->m_prev = prev;
                std::construct_at(&next->value() , value);
                prev = next;
            }
            prev->m_next = &m_dummy;
            m_dummy.m_prev = prev;
        }


        template <std::input_iterator InputIt>
        List(InputIt first , InputIt last , const Alloc& alloc = Alloc())
            : m_alloc(alloc)
        {
            auto prev = &m_dummy;
            while (first != last) {
                auto next = newNode();
                prev->m_next = next;
                next->m_prev = prev;
                std::construct_at(&next->value() , *first);
                prev = next;
                m_size++;
                ++first;
            }
            prev->m_next = &m_dummy;
            m_dummy.m_prev = prev;
        }

        List(const List& other)
            : List(other.begin() , other.end() , other.get_allocator()) {}


        List(const List& other , const Alloc& alloc)
            : List(other.begin() , other.end() , alloc) {}

        List(List&& other) noexcept
            : m_alloc(other.get_allocator())
        {
            m_dummy.m_next = other.m_dummy.m_next;
            m_dummy.m_next->m_prev = &m_dummy;
            m_dummy.m_prev = other.m_dummy.m_prev;
            m_dummy.m_prev->m_next = &m_dummy;
            m_size = other.m_size;
            other.m_size = 0;
            other.m_dummy.m_next = other.m_dummy.m_prev = &other.m_dummy;
        }

        List(List&& other , const Alloc& alloc) noexcept
            : m_alloc(alloc)
        {
            m_dummy.m_next = other.m_dummy.m_next;
            m_dummy.m_next->m_prev = &m_dummy;
            m_dummy.m_prev = other.m_dummy.m_prev;
            m_dummy.m_prev->m_next = &m_dummy;
            m_size = other.m_size;
            other.m_size = 0;
            other.m_dummy.m_next = other.m_dummy.m_prev = &other.m_dummy;
        }

        List(std::initializer_list<value_type> list , const Alloc& alloc = Alloc())
            : List(list.begin() , list.end() , alloc) {}


        List& assign(const size_type n , const value_type& value)
        {
            List(n , value , get_allocator()).swap(*this);
            return *this;
        }

        template <std::input_iterator InputIt>
        List& assign(InputIt first , InputIt last)
        {
            List(first , last , get_allocator()).swap(*this);
            return *this;
        }

        List& assign(std::initializer_list<value_type> list)
        {
            return assign(list.begin() , list.end());
        }

        List& operator=(const List& other)
        {
            List(other).swap(*this);
            return *this;
        }

        List& operator=(List&& other) noexcept
        {
            List(std::move(other)).swap(*this);
            return *this;
        }

        List& operator=(std::initializer_list<value_type> list)
        {
            List(list , get_allocator()).swap(*this);
            return *this;
        }


        ~List() noexcept
        {
            clear();
        }

        struct iterator
        {
            using iterator_category = std::bidirectional_iterator_tag;
            using value_type = T;
            using difference_type = std::ptrdiff_t;
            using pointer = T const*;
            using reference = T const&;

        private:
            friend List;
            ListNode* m_curr;

            explicit iterator(ListNode* ptr) noexcept
                : m_curr(ptr) {}

        public:
            iterator() = default;

            iterator& operator++() noexcept
            {
                m_curr = m_curr->m_next;
                return *this;
            }

            iterator operator++(int) noexcept
            {
                iterator tmp = *this;
                ++*this;
                return tmp;
            }

            iterator& operator--() noexcept
            {
                m_curr = m_curr->m_prev;
                return *this;
            }

            iterator operator--(int) noexcept
            {
                iterator tmp = *this;
                --*this;
                return tmp;
            }

            reference operator*() const noexcept
            {
                return m_curr->value();
            }

            bool operator==(const iterator& other) const noexcept
            {
                return m_curr == other.m_curr;
            }

            bool operator!=(const iterator& other) const noexcept
            {
                return m_curr != other.m_curr;
            }
        };

        struct const_iterator
        {
            using iterator_category = std::bidirectional_iterator_tag;
            using value_type = T;
            using difference_type = std::ptrdiff_t;
            using pointer = T const*;
            using reference = T const&;

        private:
            friend List;
            const ListNode* m_curr;

            explicit const_iterator(const ListNode* ptr) noexcept
                : m_curr(ptr) {}

        public:
            const_iterator() = default;

            const_iterator(iterator that) noexcept
                : m_curr(that.m_curr) {}

            explicit operator iterator() noexcept
            {
                return iterator{const_cast<ListNode*>(m_curr)};
            }

            const_iterator& operator++() noexcept
            {
                m_curr = m_curr->m_next;
                return *this;
            }

            const_iterator operator++(int) noexcept
            {
                iterator tmp = *this;
                ++*this;
                return tmp;
            }

            const_iterator& operator--() noexcept
            {
                m_curr = m_curr->m_prev;
                return *this;
            }

            const_iterator operator--(int) noexcept
            {
                iterator tmp = *this;
                --*this;
                return tmp;
            }

            const_reference operator*() const noexcept
            {
                return m_curr->value();
            }

            bool operator==(const_iterator& other) const noexcept
            {
                return m_curr == other.m_curr;
            }

            bool operator!=(const_iterator& other) const noexcept
            {
                return m_curr != other.m_curr;
            }
        };

        void clear() noexcept
        {
            ListNode* curr = m_dummy.m_next;
            while (curr != &m_dummy) {
                ListNode* next = curr->m_next;
                std::destroy_at(&curr->value());
                deleteNode(curr);
                curr = next;
            }
            m_dummy.m_next = m_dummy.m_prev = &m_dummy;
            m_size = 0;
        }

        void swap(List& other) noexcept
        {
            std::swap(m_alloc , other.get_allocator());
            std::swap(m_size , other.m_size);
            std::swap(m_dummy.m_prev , other.m_dummy.m_prev);
            std::swap(m_dummy.m_next , other.m_dummy.m_next);
        }

        template <typename... Args>
        iterator emplace(const_iterator pos , Args&&... args) noexcept
        {
            auto node = newNode();
            std::construct_at(&node->value() , std::forward<Args>(args)...);
            auto prev = const_cast<ListNode*>(pos.m_curr);
            node->m_next = prev;
            node->m_prev = prev->m_prev;
            prev->m_prev->m_next = node;
            prev->m_prev = node;
            m_size++;
            return iterator{node};
        }

        void push_back(const value_type& value)
        {
            emplace_back(value);
        }

        void push_back(value_type&& value)
        {
            emplace_back(std::move(value));
        }

        template <typename... Args>
        iterator emplace_back(Args&&... args)
        {
            return emplace(end() , std::forward<Args>(args)...);
        }

        void push_front(const value_type& value)
        {
            emplace_front(value);
        }

        void push_front(value_type&& value)
        {
            emplace_front(std::move(value));
        }

        template <typename... Args>
        iterator emplace_front(Args&&... args)
        {
            return emplace(begin() , std::forward<Args>(args)...);
        }

        iterator insert(const_iterator pos , const value_type& value)
        {
            return emplace(pos , value);
        }

        iterator insert(const_iterator pos , value_type&& value)
        {
            return emplace(pos , std::move(value));
        }


        iterator insert(const_iterator pos , size_type n , const value_type& value)
        {
            while (n--) {
                pos = emplace(pos , value);
            }
            return iterator(pos);
        }

        template <std::input_iterator InputIt>
        iterator insert(const_iterator pos , InputIt first , InputIt last)
        {
            auto prev = std::prev(pos);
            while (first != last) {
                pos = emplace(pos , *first);
                ++first;
                ++pos;
            }
            return iterator(++prev);
        }

        iterator insert(const_iterator pos , std::initializer_list<value_type> list)
        {
            return insert(pos , list.begin() , list.end());
        }

        void splice(const_iterator pos , List& list)
        {
            if (*this == list) { return; }
            auto begin = list.begin().m_curr;
            auto end = std::prev(list.end()).m_curr;
            auto node = const_cast<ListNode*>(pos.m_curr);
            begin->m_prev = node->m_prev;
            begin->m_prev->m_next = begin;
            end->m_next = node;
            node->m_prev = end;
            list.m_dummy.m_prev = list.m_dummy.m_next = &m_dummy;
        }

        void splice(const_iterator pos , List&& list)
        {
            if (*this == list) { return; }
            auto begin = list.begin().m_curr;
            auto end = std::prev(list.end()).m_curr;
            auto node = const_cast<ListNode*>(pos.m_curr);
            begin->m_prev = node->m_prev;
            begin->m_prev->m_next = begin;
            end->m_next = node;
            node->m_prev = end;
            m_size += list.m_size;
            list.m_dummy.m_prev = list.m_dummy.m_next = &m_dummy;
            list.m_size = 0;
        }

        void splice(const_iterator pos , List& other , const_iterator it)
        {
            auto node = const_cast<ListNode*>(pos.m_curr);
            auto curr = const_cast<ListNode*>(it.m_curr);
            curr->m_next->m_prev = curr->m_prev;
            curr->m_prev->m_next = curr->m_next;
            curr->m_next = node;
            curr->m_prev = node->m_prev;
            node->m_prev->m_next = curr;
            node->m_prev = curr;
            m_size++;
            --other.m_size;
        }

        void splice(const_iterator pos , List&& other , const_iterator it)
        {
            auto node = const_cast<ListNode*>(pos.m_curr);
            auto curr = const_cast<ListNode*>(it.m_curr);
            curr->m_next->m_prev = curr->m_prev;
            curr->m_prev->m_next = curr->m_next;
            curr->m_next = node;
            curr->m_prev = node->m_prev;
            node->m_prev->m_next = curr;
            node->m_prev = curr;
            m_size++;
            --other.m_size;
        }

        iterator erase(const_iterator it) noexcept
        {
            auto node = const_cast<ListNode*>(it.m_curr);
            auto next = node->m_next;
            auto prev = node->m_prev;
            next->m_prev = prev;
            prev->m_next = next;
            m_size--;
            std::destroy_at(&node->value());
            deleteNode(node);
            return iterator{next};
        }

        iterator erase(const_iterator first , const_iterator last) noexcept
        {
            while (first != last) {
                first = erase(first);
            }
            return iterator(first);
        }

        size_type remove(const T& value) noexcept
        {
            auto first = begin();
            auto last = end();
            size_type count = 0;
            while (first != last) {
                if (*first == value) {
                    first = erase(first);
                    ++count;
                }
                else {
                    ++first;
                }
            }
            return count;
        }

        template <class Pred>
        size_type remove(Pred&& pred) noexcept
        {
            auto first = begin();
            auto last = end();
            size_type count = 0;
            while (first != last) {
                if (pred(*first)) {
                    first = erase(first);
                    ++count;
                }
                else {
                    ++first;
                }
            }
            return count;
        }

        void pop_front() noexcept
        {
            erase(begin());
        }

        void pop_back() noexcept
        {
            erase(std::prev(end()));
        }


        iterator begin() noexcept
        {
            return iterator{m_dummy.m_next};
        }

        const_iterator begin() const noexcept
        {
            return const_iterator{m_dummy.m_next};
        }

        const_iterator cbegin() const noexcept
        {
            return const_iterator{m_dummy.m_next};
        }

        iterator end() noexcept
        {
            return iterator{&m_dummy};
        }

        const_iterator end() const noexcept
        {
            return const_iterator{&m_dummy};
        }

        const_iterator cend() const noexcept
        {
            return const_iterator{&m_dummy};
        }

        size_type size() const noexcept
        {
            return m_size;
        }

        bool empty() const noexcept
        {
            return m_size == 0;
        }

        const_reference front() const noexcept
        {
            return m_dummy->m_next->value();
        }

        reference front() noexcept
        {
            return m_dummy->m_next->value();
        }

        const_reference back() const noexcept
        {
            return m_dummy->m_prev->value();
        }

        reference back() noexcept
        {
            return m_dummy->m_prev->value();
        }

        Alloc get_allocator() const noexcept
        {
            return m_alloc;
        }
    };
}
