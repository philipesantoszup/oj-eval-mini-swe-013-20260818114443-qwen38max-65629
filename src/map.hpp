/**
* implement a container like std::map
*/
#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

// only for std::less<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<
   class Key,
   class T,
   class Compare = std::less <Key>
   > class map {
  public:
   /**
  * the internal type of data.
  * it should have a default constructor, a copy constructor.
  * You can use sjtu::map as value_type by typedef.
    */
   typedef pair<const Key, T> value_type;

  private:
   /**
  * internal node of the AVL tree.
  * the stored element is allocated dynamically so that neither Key nor T
  *   needs a default constructor (they only need a copy constructor).
    */
   struct Node {
       value_type *val;
       Node *left, *right, *parent;
       int height;

       Node(value_type *v, Node *p)
           : val(v), left(nullptr), right(nullptr), parent(p), height(1) {}
   };

   Node *root;
   // sentinel node: iterators pointing to it represent the past-the-end position.
   Node *head;
   size_t sz;
   Compare comp;

   int heightOf(Node *n) const {
       return n == nullptr ? 0 : n->height;
   }

   void updateHeight(Node *n) {
       int lh = heightOf(n->left), rh = heightOf(n->right);
       n->height = (lh > rh ? lh : rh) + 1;
   }

   int balanceFactor(Node *n) const {
       return heightOf(n->left) - heightOf(n->right);
   }

   // rotate around the edge (x, x->right); x->right becomes the subtree root.
   Node *rotateLeft(Node *x) {
       Node *y = x->right;
       Node *p = x->parent;
       x->right = y->left;
       if (y->left != nullptr) y->left->parent = x;
       y->left = x;
       x->parent = y;
       y->parent = p;
       if (p == head) root = y;
       else if (p->left == x) p->left = y;
       else p->right = y;
       updateHeight(x);
       updateHeight(y);
       return y;
   }

   // rotate around the edge (x, x->left); x->left becomes the subtree root.
   Node *rotateRight(Node *x) {
       Node *y = x->left;
       Node *p = x->parent;
       x->left = y->right;
       if (y->right != nullptr) y->right->parent = x;
       y->right = x;
       x->parent = y;
       y->parent = p;
       if (p == head) root = y;
       else if (p->left == x) p->left = y;
       else p->right = y;
       updateHeight(x);
       updateHeight(y);
       return y;
   }

   // update the height of x and restore balance of the subtree rooted at x.
   // returns the new root of the subtree.
   Node *rebalance(Node *x) {
       updateHeight(x);
       int bf = balanceFactor(x);
       if (bf > 1) {
           if (balanceFactor(x->left) < 0) rotateLeft(x->left);
           return rotateRight(x);
       }
       if (bf < -1) {
           if (balanceFactor(x->right) > 0) rotateRight(x->right);
           return rotateLeft(x);
       }
       return x;
   }

   // walk upwards from x (whose subtree may have changed height)
   //   rebalancing every node on the path to the root.
   void rebalanceUp(Node *x) {
       while (x != head && x != nullptr) {
           x = rebalance(x);
           x = x->parent;
       }
   }

   // physically swap the positions of two nodes in the tree.
   // b MUST be the in-order successor of a (leftmost node of a's right subtree).
   void swapNodes(Node *a, Node *b) {
       Node *pa = a->parent, *pb = b->parent;
       Node *al = a->left, *ar = a->right;
       Node *bl = b->left, *br = b->right;
       if (pb == a) {
           // b is the direct right child of a.
           b->parent = pa;
           if (pa == head) root = b;
           else if (pa->left == a) pa->left = b;
           else pa->right = b;
           b->left = al;
           if (al != nullptr) al->parent = b;
           b->right = a;
           a->parent = b;
           a->left = bl;
           if (bl != nullptr) bl->parent = a;
           a->right = br;
           if (br != nullptr) br->parent = a;
       } else {
           b->parent = pa;
           if (pa == head) root = b;
           else if (pa->left == a) pa->left = b;
           else pa->right = b;
           b->left = al;
           if (al != nullptr) al->parent = b;
           b->right = ar;
           if (ar != nullptr) ar->parent = b;
           a->parent = pb;
           if (pb->left == b) pb->left = a;
           else pb->right = a;
           a->left = bl;
           if (bl != nullptr) bl->parent = a;
           a->right = br;
           if (br != nullptr) br->parent = a;
       }
       int h = a->height;
       a->height = b->height;
       b->height = h;
   }

   Node *findNode(const Key &key) const {
       Node *cur = root;
       while (cur != nullptr) {
           if (comp(key, cur->val->first)) cur = cur->left;
           else if (comp(cur->val->first, key)) cur = cur->right;
           else return cur;
       }
       return nullptr;
   }

   // insert a node built from value; returns the new node (root must not be null-free handled outside).
   Node *insertNode(const value_type &value) {
       Node *par = head, *cur = root;
       while (cur != nullptr) {
           par = cur;
           if (comp(value.first, cur->val->first)) cur = cur->left;
           else cur = cur->right;
       }
       Node *n = new Node(new value_type(value), par);
       if (par == head) root = n;
       else if (comp(value.first, par->val->first)) par->left = n;
       else par->right = n;
       ++sz;
       rebalanceUp(par);
       return n;
   }

   void destroy(Node *n) {
       if (n == nullptr) return;
       destroy(n->left);
       destroy(n->right);
       delete n->val;
       delete n;
   }

   Node *copyTree(Node *src, Node *par) {
       if (src == nullptr) return nullptr;
       Node *n = new Node(new value_type(*(src->val)), par);
       n->height = src->height;
       n->left = copyTree(src->left, n);
       n->right = copyTree(src->right, n);
       return n;
   }

  public:
   class const_iterator;
   class iterator {
       friend class map;
       friend class const_iterator;
      private:
       map *owner;
       Node *node;
      public:
       iterator() : owner(nullptr), node(nullptr) {}

       iterator(const iterator &other) : owner(other.owner), node(other.node) {}

       iterator(map *o, Node *n) : owner(o), node(n) {}

       /**
    * iter++
        */
       iterator operator++(int) {
           iterator tmp(*this);
           ++(*this);
           return tmp;
       }

       /**
    * ++iter
        */
       iterator &operator++() {
           if (owner == nullptr || node == nullptr || node == owner->head) {
               throw invalid_iterator();
           }
           if (node->right != nullptr) {
               node = node->right;
               while (node->left != nullptr) node = node->left;
           } else {
               Node *p = node->parent;
               while (p != owner->head && node == p->right) {
                   node = p;
                   p = p->parent;
               }
               node = p;
           }
           return *this;
       }

       /**
    * iter--
        */
       iterator operator--(int) {
           iterator tmp(*this);
           --(*this);
           return tmp;
       }

       /**
    * --iter
        */
       iterator &operator--() {
           if (owner == nullptr || node == nullptr) {
               throw invalid_iterator();
           }
           if (node == owner->head) {
               // past-the-end iterator: go to the largest element.
               if (owner->root == nullptr) throw invalid_iterator();
               node = owner->root;
               while (node->right != nullptr) node = node->right;
               return *this;
           }
           if (node->left != nullptr) {
               node = node->left;
               while (node->right != nullptr) node = node->right;
           } else {
               Node *p = node->parent;
               while (p != owner->head && node == p->left) {
                   node = p;
                   p = p->parent;
               }
               if (p == owner->head) throw invalid_iterator();
               node = p;
           }
           return *this;
       }

       value_type &operator*() const {
           if (owner == nullptr || node == nullptr || node == owner->head) {
               throw invalid_iterator();
           }
           return *(node->val);
       }

       bool operator==(const iterator &rhs) const {
           return owner == rhs.owner && node == rhs.node;
       }

       bool operator==(const const_iterator &rhs) const;

       /**
    * some other operator for iterator.
        */
       bool operator!=(const iterator &rhs) const {
           return !(*this == rhs);
       }

       bool operator!=(const const_iterator &rhs) const {
           return !(*this == rhs);
       }

       /**
    * for the support of it->first.
    * See <http://kelvinh.github.io/blog/2013/11/20/overloading-of-member-access-operator-dash-greater-than-symbol-in-cpp/> for help.
        */
       value_type *operator->() const
           noexcept {
           return node->val;
       }
   };
   class const_iterator {
       friend class map;
       friend class iterator;
      private:
       const map *owner;
       Node *node;
      public:
       const_iterator() : owner(nullptr), node(nullptr) {}

       const_iterator(const const_iterator &other) : owner(other.owner), node(other.node) {}

       const_iterator(const iterator &other) : owner(other.owner), node(other.node) {}

       const_iterator(const map *o, Node *n) : owner(o), node(n) {}

       const_iterator operator++(int) {
           const_iterator tmp(*this);
           ++(*this);
           return tmp;
       }

       const_iterator &operator++() {
           if (owner == nullptr || node == nullptr || node == owner->head) {
               throw invalid_iterator();
           }
           if (node->right != nullptr) {
               node = node->right;
               while (node->left != nullptr) node = node->left;
           } else {
               Node *p = node->parent;
               while (p != owner->head && node == p->right) {
                   node = p;
                   p = p->parent;
               }
               node = p;
           }
           return *this;
       }

       const_iterator operator--(int) {
           const_iterator tmp(*this);
           --(*this);
           return tmp;
       }

       const_iterator &operator--() {
           if (owner == nullptr || node == nullptr) {
               throw invalid_iterator();
           }
           if (node == owner->head) {
               if (owner->root == nullptr) throw invalid_iterator();
               node = owner->root;
               while (node->right != nullptr) node = node->right;
               return *this;
           }
           if (node->left != nullptr) {
               node = node->left;
               while (node->right != nullptr) node = node->right;
           } else {
               Node *p = node->parent;
               while (p != owner->head && node == p->left) {
                   node = p;
                   p = p->parent;
               }
               if (p == owner->head) throw invalid_iterator();
               node = p;
           }
           return *this;
       }

       const value_type &operator*() const {
           if (owner == nullptr || node == nullptr || node == owner->head) {
               throw invalid_iterator();
           }
           return *(node->val);
       }

       bool operator==(const const_iterator &rhs) const {
           return owner == rhs.owner && node == rhs.node;
       }

       bool operator==(const iterator &rhs) const {
           return owner == rhs.owner && node == rhs.node;
       }

       bool operator!=(const const_iterator &rhs) const {
           return !(*this == rhs);
       }

       bool operator!=(const iterator &rhs) const {
           return !(*this == rhs);
       }

       const value_type *operator->() const
           noexcept {
           return node->val;
       }
   };

   /**
  * two constructors
    */
   map() : root(nullptr), head(new Node(nullptr, nullptr)), sz(0), comp() {}

   map(const map &other)
       : root(nullptr), head(new Node(nullptr, nullptr)), sz(other.sz), comp(other.comp) {
       root = copyTree(other.root, head);
   }

   /**
  * assignment operator
    */
   map &operator=(const map &other) {
       if (this == &other) return *this;
       destroy(root);
       root = copyTree(other.root, head);
       sz = other.sz;
       comp = other.comp;
       return *this;
   }

   /**
  * Destructor
    */
   ~map() {
       destroy(root);
       root = nullptr;
       delete head;
       head = nullptr;
   }

   /**
  * access specified element with bounds checking
  * Returns a reference to the mapped value of the element with key equivalent to key.
  * If no such element exists, an exception of type `index_out_of_bound'
    */
   T &at(const Key &key) {
       Node *n = findNode(key);
       if (n == nullptr) throw index_out_of_bound();
       return n->val->second;
   }

   const T &at(const Key &key) const {
       Node *n = findNode(key);
       if (n == nullptr) throw index_out_of_bound();
       return n->val->second;
   }

   /**
  * access specified element
  * Returns a reference to the value that is mapped to a key equivalent to key,
  *   performing an insertion if such key does not already exist.
    */
   T &operator[](const Key &key) {
       Node *n = findNode(key);
       if (n != nullptr) return n->val->second;
       return insertNode(value_type(key, T()))->val->second;
   }

   /**
  * behave like at() throw index_out_of_bound if such key does not exist.
    */
   const T &operator[](const Key &key) const {
       return at(key);
   }

   /**
  * return a iterator to the beginning
    */
   iterator begin() {
       if (root == nullptr) return iterator(this, head);
       Node *n = root;
       while (n->left != nullptr) n = n->left;
       return iterator(this, n);
   }

   const_iterator cbegin() const {
       if (root == nullptr) return const_iterator(this, head);
       Node *n = root;
       while (n->left != nullptr) n = n->left;
       return const_iterator(this, n);
   }

   /**
  * return a iterator to the end
  * in fact, it returns past-the-end.
    */
   iterator end() {
       return iterator(this, head);
   }

   const_iterator cend() const {
       return const_iterator(this, head);
   }

   /**
  * checks whether the container is empty
  * return true if empty, otherwise false.
    */
   bool empty() const {
       return sz == 0;
   }

   /**
  * returns the number of elements.
    */
   size_t size() const {
       return sz;
   }

   /**
  * clears the contents
    */
   void clear() {
       destroy(root);
       root = nullptr;
       sz = 0;
   }

   /**
  * insert an element.
  * return a pair, the first of the pair is
  *   the iterator to the new element (or the element that prevented the insertion),
  *   the second one is true if insert successfully, or false.
    */
   pair<iterator, bool> insert(const value_type &value) {
       Node *cur = root, *par = head;
       while (cur != nullptr) {
           par = cur;
           if (comp(value.first, cur->val->first)) {
               cur = cur->left;
           } else if (comp(cur->val->first, value.first)) {
               cur = cur->right;
           } else {
               return pair<iterator, bool>(iterator(this, cur), false);
           }
       }
       Node *n = new Node(new value_type(value), par);
       if (par == head) root = n;
       else if (comp(value.first, par->val->first)) par->left = n;
       else par->right = n;
       ++sz;
       rebalanceUp(par);
       return pair<iterator, bool>(iterator(this, n), true);
   }

   /**
  * erase the element at pos.
  *
  * throw if pos pointed to a bad element (pos == this->end() || pos points an element out of this)
    */
   void erase(iterator pos) {
       if (pos.owner != this || pos.node == nullptr || pos.node == head) {
           throw invalid_iterator();
       }
       Node *n = pos.node;
       if (n->left != nullptr && n->right != nullptr) {
           // swap the node with its in-order successor in the tree structure,
           //   never assigning the stored value (Key may not be assignable).
           Node *s = n->right;
           while (s->left != nullptr) s = s->left;
           swapNodes(n, s);
       }
       // now n has at most one child.
       Node *child = (n->left != nullptr) ? n->left : n->right;
       Node *par = n->parent;
       if (par == head) root = child;
       else if (par->left == n) par->left = child;
       else par->right = child;
       if (child != nullptr) child->parent = par;
       delete n->val;
       delete n;
       --sz;
       rebalanceUp(par);
   }

   /**
  * Returns the number of elements with key
  *   that compares equivalent to the specified argument,
  *   which is either 1 or 0
  *     since this container does not allow duplicates.
  * The default method of check the equivalence is !(a < b || b > a)
    */
   size_t count(const Key &key) const {
       return findNode(key) != nullptr ? 1 : 0;
   }

   /**
  * Finds an element with key equivalent to key.
  * key value of the element to search for.
  * Iterator to an element with key equivalent to key.
  *   If no such element is found, past-the-end (see end()) iterator is returned.
    */
   iterator find(const Key &key) {
       Node *n = findNode(key);
       if (n == nullptr) return iterator(this, head);
       return iterator(this, n);
   }

   const_iterator find(const Key &key) const {
       Node *n = findNode(key);
       if (n == nullptr) return const_iterator(this, head);
       return const_iterator(this, n);
   }
};

template<class Key, class T, class Compare>
bool map<Key, T, Compare>::iterator::operator==(
   const typename map<Key, T, Compare>::const_iterator &rhs) const {
   return owner == rhs.owner && node == rhs.node;
}

}

#endif
