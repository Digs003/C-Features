#include <utility>

// =============================================================
// Design choice
// =============================================================
// CHOICE 1: unique_ptr holds a pointer and a deleter as separate members
// class unique_ptr {
//     T* ptr_;
//     Deleter deleter_;
// };
//
// ptr_       → 8 bytes
// deleter_   → at least 1 byte
// ---------------------------
// total      → at least 16 bytes (after padding)
//
// Even if Deleter is empty, C++ guarantees:
//
// Every object must have unique address
// so empty class still takes at least 1 byte.
// So empty deleter still costs memory.            
//
//
// CHOICE 2: unique_ptr inherits from the deleter, and only holds the pointer as a member
// class unique_ptr : private Deleter {
//    T* ptr_;
// };
// Empty base classes are allowed to take ZERO space. This is called Empty Base Optimization (EBO).
// So if Deleter is empty, it takes zero space, and unique_ptr only takes space for the pointer.
// ptr_       → 8 bytes
// deleter    → 0 bytes (if empty)
// ---------------------------
// total      → 8 bytes (if deleter is empty), otherwise 8 + size of deleter
//


// ============================================================
// Default Deleters
// ============================================================
template <typename T>
struct default_delete{
  constexpr default_delete() noexcept = default;
  void operator()(T* ptr) const noexcept {
    static_assert(sizeof(T) > 0, "can't delete pointer to incomplete type");
    delete ptr;
  }
};

template <typename T>
struct default_delete<T[]>{
  constexpr default_delete() noexcept = default;
  void operator()(T* ptr) const noexcept {
    static_assert(sizeof(T) > 0, "can't delete pointer to incomplete type");
    delete[] ptr;
  }
};

// ============================================================
// Unique Pointer
// ===========================================================

template<typename T, typename Deleter = default_delete<T>>
class unique_ptr: private Deleter {
public:
  using pointer = T*;
  using element_type = T;
  using deleter_type = Deleter;
  
  // Constructors
  constexpr unique_ptr() noexcept
      : ptr_(nullptr), Deleter() {}
  
  explicit unique_ptr(pointer ptr) noexcept
      : ptr_(ptr), Deleter() {}

  unique_ptr(pointer ptr, const Deleter& d) noexcept
      : ptr_(ptr), Deleter(d) {}

  unique_ptr(pointer ptr, Deleter&& d) noexcept
      : ptr_(ptr), Deleter(std::move(d)) {}

  //Move constructor
  unique_ptr(unique_ptr&& other) noexcept
      : ptr_(other.release()), Deleter(std::move(other.get_deleter())) {}

  //Move assignment
  unique_ptr& operator=(unique_ptr&& other) noexcept {
    if(this != &other) {
      reset(other.release());
      get_deleter() = std::forward<Deleter>(other.get_deleter());
    }
    return *this;
  }
  
  unique_ptr(const unique_ptr&) = delete;
  unique_ptr& operator=(const unique_ptr&) = delete;

  // Destructor
  ~unique_ptr() {
    if(ptr_) {
      get_deleter()(ptr_);
    }
  }

  // Observers
  pointer get() const noexcept {
    return ptr_;
  }

  deleter_type& get_deleter() noexcept {
    return *this;
  }
  
  const deleter_type& get_deleter() const noexcept {
    return *this;
  }

  explicit operator bool() const noexcept {
    return ptr_ != nullptr;
  }
  
  T& operator*() const {
    return *ptr_;
  }

  T* operator->() const noexcept {
    return ptr_;
  }
  
  // Modifiers
  pointer release() noexcept {
    pointer temp = ptr_;
    ptr_ = nullptr;
    return temp;
  }

  void reset(pointer ptr = nullptr) noexcept {
    pointer old_ptr = ptr_;
    ptr_ = ptr;
    if(old_ptr){
      get_deleter()(old_ptr);
    }
  }
  
  void swap(unique_ptr& other) noexcept {
    using std::swap;
    swap(ptr_, other.ptr_);
    swap(get_deleter(), other.get_deleter());
  }
private:
  pointer ptr_;
};


  
// ==============================================================
// Array specialization
// =============================================================

template<typename T, typename Deleter>
class unique_ptr<T[], Deleter>: private Deleter {
public:
  using pointer = T*;
  using element_type = T;
  using deleter_type = Deleter;

  // Constructors, destructor, and member functions are similar to the primary template,
  // but adapted for array semantics (e.g., operator[] instead of operator* and operator->).
  
  // ... (similar implementation as above, but with array semantics)
// For brevity, the implementation is omitted here, but it would follow the same pattern as the primary template,
// with adjustments for array handling (e.g., operator[] instead of operator* and operator->)
};
