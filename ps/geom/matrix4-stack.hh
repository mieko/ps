#ifndef PS_GEOM_MATRIX4_STACK_HH
#define PS_GEOM_MATRIX4_STACK_HH

#include "matrix4.hh"

#include <deque>

namespace Ps {

  class Matrix4Stack
  {
  public:
    Matrix4Stack();

    bool            operator==(const Matrix4Stack&) const;

    size_t          size() const;
    void            push();
    void            push(const Matrix4& m);
    void            pop();

          Matrix4&  top();
    const Matrix4&  top() const;

    operator        Matrix4&();
    operator const  Matrix4&() const;

  private:
    std::deque<Matrix4> stack;
  };


  inline Matrix4Stack::Matrix4Stack()
  {
    stack.push_back(Matrix4());
  }

  inline bool Matrix4Stack::operator==(const Matrix4Stack& rhs) const
  {
    return stack == rhs.stack;
  }

  inline size_t Matrix4Stack::size() const
  {
    return stack.size();
  }

  inline void Matrix4Stack::push(const Matrix4& m)
  {
    stack.push_back(m);
  }

  inline void Matrix4Stack::push()
  {
    push(top());
  }

  inline void Matrix4Stack::pop()
  {
    stack.pop_back();
  }

  inline Matrix4& Matrix4Stack::top()
  {
    return stack.back();
  }

  inline const Matrix4& Matrix4Stack::top() const
  {
    return stack.back();
  }

  inline Matrix4Stack::operator Matrix4&()
  {
    return top();
  }

  inline Matrix4Stack::operator const Matrix4&() const
  {
    return top();
  }
}

#endif
