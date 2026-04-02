// VexVision
//
// This is free software licensed under the GNU LGPL v2.1.
// You may redistribute and/or modify it under the terms of that license.
//
// See the LICENSE file in the project root for details.
//

#pragma once

#include <vector>

enum class ActivationType {
    RELU,
    SOFTMAX,
    LINEAR
};

struct DenseLayerDef {
    int inputSize;
    int outputSize;
    const float* weights; // [input][output]
    const float* biases;  // [output]
    ActivationType activation;
};

struct DenseNetworkDef {
    int inputSize;
    int outputSize;
    int layerCount;
    const DenseLayerDef* layers;
};

class DenseNetwork {
  public:
    explicit DenseNetwork(const DenseNetworkDef& def);

    void evaluate(const std::vector<float>& input, std::vector<float>& output) const;

  private:
    DenseNetworkDef m_def;

    static void apply_relu(std::vector<float>& values);
    static void apply_softmax(std::vector<float>& values);
};
