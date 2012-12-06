#include "atlas.hh"
#include "rect.hh"
#include "size.hh"

namespace Ps {

  namespace {

    class Node
    {
    public:
      Node(Rect rect);
      Node(const Node& rhs);       /* shallow copy */
      ~Node();

      Node* clone() const;

      template<typename T>
      void   collect_leaves(T* dst);

      bool   leaf() const;
      Node*  insert(void* id, Size size);

    public:
      Rect  rect;
      Node* left;
      Node* right;
      void* data;
    };

    inline Node::Node(Rect rect)
     : rect(rect), left(0), right(0), data(0)
    {
      ;
    }

    /* shallow copy */
    inline Node::Node(const Node& rhs)
     : rect(rhs.rect), left(0), right(0), data(rhs.data)
    {
      ;
    }

    inline bool Node::leaf() const
    {
      return !left && !right;
    }

    inline Node::~Node()
    {
      delete left;
      delete right;
    }


    template<typename T>
    void Node::collect_leaves(T* dst)
    {
      if (leaf()) {
        dst->push_back(this);
      } else {
        assert(left && right);
        left->collect_leaves(dst);
        right->collect_leaves(dst);
      }
    }


    Node* Node::clone() const
    {
      Node* ret  = new Node(rect);
      ret->data  = this->data;

      assert((left && right) || (!left && !right));
      if (! leaf()) {
        ret->left  = left->clone();
        ret->right = right->clone();
      }

      return ret;
    }

    Node* Node::insert(void* id, Size size)
    {
      assert(id != 0);

      if (! leaf()) {
        Node* result = 0;
        result = result ? result : left->insert(id, size);
        result = result ? result : right->insert(id, size);
        return result;
      }

      /* occupied. */
      if (data != 0)
        return 0;

      /* too small */
      if (! Size(rect).can_fit(size))
        return 0;

      /* perfect */
      if (Size(rect) == size) {
        data = id;
        return this;
      }

      unsigned dw = rect.w() - size.w;
      unsigned dh = rect.h() - size.h;
      if (dw > dh) {
        left = new Node(Rect(Point(rect.x(), rect.y()),
                            Point(rect.x() + size.w - 1, rect.y2())));
        right = new Node(Rect(Point(rect.x() + size.w, rect.y()),
                              Point(rect.x2(), rect.y2())));
      } else {
        left  = new Node(Rect(Point(rect.x(), rect.y()),
                              Point(rect.x2(), rect.x() + size.h - 1)));
        right = new Node(Rect(Point(rect.x(), rect.y() + size.h - 1),
                              Point(rect.x2(), rect.y2())));
      }

      return left->insert(id, size);
    }
  }


  struct Atlas::Impl
  {
    typedef std::pair<void*, Node*> IndexEntry;
    typedef std::vector<IndexEntry> Index;

    Atlas*   inst;
    Size     size;
    unsigned border_width;
    unsigned free_area;
    Node*    root;
    Index    index;

    Impl(Atlas*      inst,
         const Size& size,
         unsigned    border_width)
     : inst(inst),
       size(size),
       border_width(border_width),
       free_area(size.area()),
       root(new Node(size))
    {
      ;
    }

    ~Impl()
    {
      delete root;
    }

    static bool biggest_desc_cmp(const Node* l, const Node* r)
    {
      return Size(l->rect) < Size(r->rect);
    }

    Size bordered_size(const Size& in) const
    {
      return in + border_width;
    }

    void rebuild_index();
  };

  void Atlas::Impl::rebuild_index()
  {
    std::vector<Node*> flat;
    root->collect_leaves(&flat);

    index.clear();

    for (auto& it: flat)
      index.push_back(IndexEntry(it->data, it));
    std::sort(index.begin(), index.end());
  }



  Atlas::Atlas(const Size& size,
               unsigned    border_width)
   : impl(new Impl(this, size, border_width))
  {
    ;
  }

  Atlas::~Atlas()
  {
    delete impl;
  }

  bool Atlas::pack(void* id, const Size& size, Rect* dst)
  {
    assert(id != 0);

    Size     puffed_size = impl->bordered_size(size.ceil());
    unsigned puffed_area = puffed_size.area();

    if (impl->free_area < puffed_area)
      return false;

    Node* new_node = impl->root->insert(id, puffed_size);
    if (new_node) {
      impl->free_area -= puffed_area;

      Impl::IndexEntry new_entry(id, new_node);
      Impl::Index::iterator index_pos
        = std::lower_bound(impl->index.begin(), impl->index.end(), new_entry);
      impl->index.insert(index_pos, new_entry);

      return true;
    } else {
      return false;
    }
  }

  bool Atlas::get(void* id, Rect* dst)
  {
    Impl::Index::iterator it = std::lower_bound(impl->index.begin(),
                                                impl->index.end(),
                                                Impl::IndexEntry(id, 0));
    if (it == impl->index.end())
      return false;
    *dst = it->second->rect;
    return true;
  }

  Rect Atlas::remove(void* id)
  {
    Impl::Index::iterator it = std::lower_bound(impl->index.begin(),
                                                impl->index.end(),
                                                Impl::IndexEntry(id, 0));
    if (it == impl->index.end())
      return Rect();

    assert(it->second->leaf());
    it->second->data = 0;
    Rect ret = it->second->rect;
    impl->index.erase(it);
    return ret;
  }

  bool Atlas::re_sort()
  {
    std::vector<Node*> nodes;
    impl->root->collect_leaves(&nodes);
    std::sort(nodes.begin(), nodes.end(), Impl::biggest_desc_cmp);

    bool success = true;

    Node* new_root = new Node(impl->size);
    Impl::Index new_index;

    for (auto it: nodes) {
      Node* new_node = new_root->insert(it->data, Size(it->rect));
      if (new_node) {
        new_index.push_back(Impl::IndexEntry(new_node->data, new_node));
      } else {
        success = false;
        break;
      }
    }

    if (success) {
      delete impl->root;
      impl->root  = new_root;
      impl->index = new_index;
      std::sort(impl->index.begin(), impl->index.end());
    } else {
      delete new_root;
    }
    return success;
  }

  void Atlas::resize(const Size& new_size)
  {
    assert(new_size >= impl->size);
    if (impl->size <  new_size) {
      Node* new_root = new Node(new_size);
      Node* replaced = new_root->insert(impl->root->data,
                                        Size(impl->root->rect));

      replaced->left = impl->root->left;
      replaced->right = impl->root->right;
      assert(replaced->rect == impl->root->rect);

      impl->root->left = 0;
      impl->root->right = 0;
      delete impl->root;
      impl->root = new_root;

      if (impl->root->leaf())
        impl->rebuild_index();
    }
  }

  unsigned Atlas::free_area() const
  {
    return impl->free_area;
  }
}