#ifndef PS_ANIM_PROPERTY_HH
#define PS_ANIM_PROPERTY_HH

/* Ps::Property binds together a getter and a setter.  The concrete 
 * implementation that tends to get used the most is MemberProperty.
 *
 * Some of the implementation (see Ps::member_property) is downright nasty, to 
 * allow all sorts of combinations of values and const-refs to work, as well as
 * trying to ensure it can deduce which setter to use in the case of overloads.
 *
 * In interfaces, I suggest you accept Property<T> as function arguments.  It 
 * has get() and set() methods that will effect the underlying object.
 * 
 * The typical way to get a property is a macro, that saves a bit of 
 * boilerplate:
 *
 *   auto v = ps_property(obj_ptr, opacity);
 *
 * This works in Ps because of its consistent "something" and "set_something"
 * getters and setters.
 *
 * v.get() and v.set(some_value) now work the same as obj_ptr->opacity(), and
 * obj_ptr->set_opacity(some_value).  Idea is, you can now have a container of
 * homogenious properties, not knowing where they came from.  The animation
 * system lives and breathes these.
 *
 */

namespace Ps {

  class AbstractProperty
  {
  public:
    AbstractProperty() {}
    virtual AbstractProperty* clone() const = 0;
    virtual ~AbstractProperty() {}
  };

  
  template<typename T>
  class Property: public AbstractProperty
  {
  public:
    typedef typename std::remove_reference<T>::type PropertyType;

    virtual Property<T>*  clone() const override = 0;

    virtual PropertyType  get() const = 0;
    virtual void          set(const PropertyType&) const = 0;
  };

  
  /* It's useful to have "unbound" member properties, so we add get/set which  
   * take an instance. */
  template<typename T, typename PropType,
           typename GetterMethod, typename SetterMethod>
  class MemberProperty: public Property<PropType>
  {
  public:
    typedef Property<PropType> Super;
    typedef typename Super::PropertyType PropertyType;
    
    MemberProperty(T* object, GetterMethod getter, SetterMethod setter)
     : object(object), getter(getter), setter(setter)
    {
      ;
    }

    virtual MemberProperty<T, PropType, GetterMethod, SetterMethod>*
    clone() const override
    {
      return new MemberProperty<T, PropType,
                                GetterMethod, SetterMethod>(object,
                                                            getter,
                                                            setter);
    }

    virtual PropertyType get(T* object) const
    {
      assert(object != nullptr);
      return (object->*getter)();
    }

    virtual PropertyType get() const override
    {
      assert(bound());
      return get(object);
    }

    virtual void set(T* object, const PropertyType& v) const
    {
      assert(object != nullptr);
      (object->*setter)(v);
    }

    virtual void set(const PropertyType& v) const override
    {
      assert(bound());
      set(object, v);
    }

    T* bound() const
    {
      return object;
    }

    void bind(T* obj)
    {
      this->object = obj;
    }
    
  private:
    T*           object = nullptr;
    GetterMethod getter = nullptr;
    SetterMethod setter = nullptr;
  };


  namespace Impl {
    /* helper that deduces argument */
    template<typename T>
    T prop_k(T&);

    /* If given type T, and a getter method G, deduce T::G's return type */
    template<typename T, typename G>
    auto result_of_sig(const T* obj, G g) -> decltype((obj->*g)());

    /* Same, but doesn't require instance */
    template<typename T, typename G>
    auto result_of_sig() -> decltype(result_of_sig((T*)0, (G)0));
  }

  /* This specific list of template params/signature allows for function
   * deduction where the setter argument to be different than the getter return 
   * value, and for overloaded members, e.g., set_scale which has a 
   * few overloads.
   *
   * Don't think too hard, it sucks.
   */
  template<typename TS, typename TG, typename ArgT, typename R1>
  MemberProperty<TS,
                decltype(Impl::result_of_sig<TG, R1 (TG::*)() const>()),
                R1 (TG::*)() const, void (TS::*)(ArgT)>
  member_property(TS* obj,
                  R1 (TG::*get)() const,
                  void (TS::*set)(ArgT))
  {
    return MemberProperty<TS,
                          decltype(Impl::result_of_sig<TG, R1 (TG::*)() const>()),
                          R1 (TG::*)() const, void (TS::*)(ArgT)>
         (obj, get, set);
  }

}


#define ps_property(obj, k)                                              \
  ::Ps::member_property((obj),                                           \
                         &decltype(::Ps::Impl::prop_k(*(obj)))::k,       \
                         &decltype(::Ps::Impl::prop_k(*(obj)))::set_##k)


#endif