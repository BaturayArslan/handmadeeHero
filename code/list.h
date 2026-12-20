#ifndef _LIST_H
#define _LIST_H

#include "utils.h"
#include <stdlib.h>
#include <string.h>

#define DEFINE_LIST(TYPE, NAME)                                                \
  struct NAME##List {                                                          \
    TYPE *_container;                                                          \
    unsigned int _length;                                                      \
    unsigned int _capacity;                                                    \
  };                                                                           \
                                                                               \
  inline NAME##List *Make##NAME##List(unsigned int capacity) {                 \
    if (capacity == 0) {                                                       \
      capacity = 10;                                                           \
    }                                                                          \
    NAME##List *instance = (NAME##List *)malloc(sizeof(NAME##List));           \
    Assert(instance);                                                          \
    instance->_container = (TYPE *)malloc(sizeof(TYPE) * capacity);            \
    Assert(instance->_container);                                              \
    instance->_capacity = capacity;                                            \
    instance->_length = 0;                                                     \
    return instance;                                                           \
  }                                                                            \
                                                                               \
  inline void Clear##NAME##List(NAME##List *instance) {                        \
    instance->_length = 0;                                                     \
  }                                                                            \
                                                                               \
  inline void Destroy##NAME##List(NAME##List **pp_instance) {                  \
    if (!pp_instance || !*pp_instance) {                                       \
      return;                                                                  \
    }                                                                          \
    NAME##List *p_instance = *pp_instance;                                     \
    free(p_instance->_container);                                              \
    p_instance->_container = NULL;                                             \
    free(p_instance);                                                          \
    *pp_instance = NULL;                                                        \
  }                                                                            \
                                                                               \
  inline void Grow##NAME##List(NAME##List *instance) {                         \
    unsigned int newCapacity = instance->_capacity * 2;                        \
    TYPE *newContainer = (TYPE *)malloc(sizeof(TYPE) * newCapacity);           \
    Assert(newContainer);                                                      \
    memcpy(newContainer, instance->_container,                                 \
           sizeof(TYPE) * instance->_length);                                  \
    instance->_capacity = newCapacity;                                         \
    free(instance->_container);                                                \
    instance->_container = newContainer;                                       \
  }                                                                            \
                                                                               \
  inline void Add##NAME##List(NAME##List *instance, TYPE *newElement) {        \
    if (instance->_length >= instance->_capacity) {                            \
      Grow##NAME##List(instance);                                              \
    }                                                                          \
    instance->_container[instance->_length] = *newElement;                     \
    instance->_length++;                                                       \
  }                                                                            \
                                                                               \
  inline void Reverse##NAME##List(NAME##List *instance) {                      \
    if (instance->_length <= 1) {                                              \
      return;                                                                  \
    }                                                                          \
    unsigned int halfPoint = instance->_length / 2;                            \
    unsigned int length = instance->_length;                                   \
    TYPE *container = instance->_container;                                    \
    for (unsigned int i = 0; i < halfPoint; i++) {                             \
      TYPE tmp = container[i];                                                 \
      container[i] = container[length - 1 - i];                                \
      container[length - 1 - i] = tmp;                                         \
    }                                                                          \
  }                                                                            \
                                                                               \
  inline bool Pop##NAME##List(NAME##List *instance, TYPE *out) {               \
    if (instance->_length == 0) {                                              \
      return false;                                                            \
    }                                                                          \
    *out = instance->_container[instance->_length - 1];                        \
    instance->_length--;                                                       \
    return true;                                                               \
  }                                                                            \
                                                                               \
  inline unsigned int GetLength##NAME##List(NAME##List *instance) {            \
    return instance->_length;                                                  \
  }                                                                            \
                                                                               \
  inline TYPE Get##NAME(NAME##List *instance, unsigned int index) {            \
    Assert(index < instance->_length);                                         \
    return instance->_container[index];                                        \
  }
#endif
