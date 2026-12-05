#ifndef _LIST_H
#define _LIST_H

#define DEFINE_LIST(TYPE, NAME)                                                \
  struct NAME##List {                                                          \
    TYPE *_container;                                                          \
    unsigned int _length;                                                      \
    unsigned int _capacity;                                                    \
  };                                                                           \
                                                                               \
  NAME##List *Make##NAME##List(unsigned int capacity) {                        \
    NAME##List *instance = (NAME##List *)malloc(sizeof(NAME##List));           \
    instance->_container = (TYPE *)malloc(sizeof(TYPE) * capacity);            \
    instance->_capacity = capacity;                                            \
    instance->_length = 0;                                                     \
    return instance;                                                           \
  }                                                                            \
                                                                               \
  void Clear##NAME##List(NAME##List *instance) {                               \
    free(instance->_container);                                                \
    instance->_length = 0;                                                     \
    instance->_container = NULL;                                               \
  }                                                                            \
                                                                               \
  void Grow##NAME##List(NAME##List *instance) {                                \
    unsigned int newCapacity = instance->_capacity * 2;                        \
    TYPE *newContainer = (TYPE *)malloc(sizeof(TYPE) * newCapacity);           \
    memcpy(newContainer, instance->_container,                                 \
           sizeof(TYPE) * instance->_length);                                  \
    instance->_capacity = newCapacity;                                         \
    free(instance->_container);                                                \
    instance->_container = newContainer;                                       \
  }                                                                            \
                                                                               \
  void Add##NAME##List(NAME##List *instance, TYPE *newElement) {               \
    if (instance->_length >= instance->_capacity) {                            \
      Grow##NAME##List(instance);                                              \
    }                                                                          \
    instance->_container[instance->_length] = *newElement;                     \
    instance->_length++;                                                       \
  }                                                                            \
                                                                               \
  void Reverse##NAME##List(NAME##List *instance) {                             \
    if (instance->_length <= 1) {                                              \
      return;                                                                  \
    }                                                                          \
    unsigned int halfPoint = instance->_length / 2;                            \
    unsigned int length = instance->_length;                                   \
    Input *container = instance->_container;                                   \
    for (int i = 0; i < halfPoint; i++) {                                      \
      Input tmp = container[i];                                                \
      container[i] = container[length - 1 - i];                                \
      container[length - 1 - i] = tmp;                                         \
    }                                                                          \
  }                                                                            \
                                                                               \
  bool Pop##NAME##List(NAME##List *instance, TYPE *out) {                      \
    if (instance->_length == 0) {                                              \
      return false;                                                            \
    }                                                                          \
    *out = instance->_container[instance->_length - 1];                        \
    instance->_length--;                                                       \
    return true;                                                               \
  }                                                                            \
                                                                               \
  unsigned int GetLength##NAME##List(NAME##List *instance) {                   \
    return instance->_length;                                                  \
  }                                                                            \
                                                                               \
  TYPE Get##NAME(NAME##List *instance, unsigned int index) {                   \
    return instance->_container[index];                                        \
  }

#endif
