// VexVision
//
// This is free software licensed under the GNU LGPL v2.1.
// You may redistribute and/or modify it under the terms of that license.
//
// See the LICENSE file in the project root for details.
//

#include "dense_network.h"

#include <algorithm>
#include <cmath>

DenseNetwork::DenseNetwork(const DenseNetworkDef& def)
    : m_def(def) {}

void DenseNetwork::apply_relu(std::vector<float>& values) {
    for (float& v : values) {
        if (v < 0.0f) {
            v = 0.0f;
        }
    }
}

void DenseNetwork::apply_softmax(std::vector<float>& values) {
    if (values.empty()) {
        return;
    }

    float maxVal = values[0];
    for (float v : values) {
        if (v > maxVal) {
            maxVal = v;
        }
    }

    float sum = 0.0f;
    for (float& v : values) {
        v = std::exp(v - maxVal);
        sum += v;
    }

    if (sum <= 0.0f) {
        return;
    }

    for (float& v : values) {
        v /= sum;
    }
}

void DenseNetwork::evaluate(const std::vector<float>& input, std::vector<float>& output) const {
    if (static_cast<int>(input.size()) != m_def.inputSize) {
        output.assign(m_def.outputSize, 0.0f);
        return;
    }

    std::vector<float> current = input;
    std::vector<float> next;

    for (int layerIdx = 0; layerIdx < m_def.layerCount; ++layerIdx) {
        const DenseLayerDef& layer = m_def.layers[layerIdx];

        if (static_cast<int>(current.size()) != layer.inputSize) {
            output.assign(m_def.outputSize, 0.0f);
            return;
        }

        next.assign(layer.outputSize, 0.0f);

        for (int out = 0; out < layer.outputSize; ++out) {
            float acc = layer.biases[out];

            for (int in = 0; in < layer.inputSize; ++in) {
                const float w = layer.weights[in * layer.outputSize + out];
                acc += current[in] * w;
            }

            next[out] = acc;
        }

        switch (layer.activation) {
            case ActivationType::RELU:
                apply_relu(next);
                break;
            case ActivationType::SOFTMAX:
                apply_softmax(next);
                break;
            case ActivationType::LINEAR:
                break;
        }

        current.swap(next);
    }

    output = current;
}