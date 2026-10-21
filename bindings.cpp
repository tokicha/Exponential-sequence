#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "CachedHybridEngine.hpp"

namespace py = pybind11;
using namespace exponential_sequence;

PYBIND11_MODULE(hybrid_engine_cpp, m) {
    py::class_<CachedHybridSequenceEngine>(m, "CachedHybridSequenceEngine")
        .def(py::init<int>())
        .def("get_hybrid_theta", &CachedHybridSequenceEngine::get_hybrid_theta)
        .def("get_all_freqs", &CachedHybridSequenceEngine::get_all_freqs)
        .def("get_dim", &CachedHybridSequenceEngine::get_dim);
}

