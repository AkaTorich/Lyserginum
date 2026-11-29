#include "networks.h"

namespace acidum
{
    using namespace part;

    namespace
    {
        // Fills a network's matrices by trying each state and each input alone: `eval` returns the currents'
        // effect (the states' derivatives) and the outputs for a given state and input
        template <typename Eval>
        Network probe (int states, int inputs, int outputs, Eval&& eval)
        {
            Network net;
            net.states = states;
            net.inputs = inputs;
            net.outputs = outputs;
            double x[Network::kMaxStates], u[Network::kMaxInputs], dx[Network::kMaxStates], y[Network::kMaxOutputs];

            for (int j = 0; j < states; ++j)
            {
                std::fill (x, x + Network::kMaxStates, 0.0);
                std::fill (u, u + Network::kMaxInputs, 0.0);
                x[j] = 1.0;
                eval (x, u, dx, y);
                for (int i = 0; i < states; ++i)
                    net.A[i][j] = dx[i];
                for (int o = 0; o < outputs; ++o)
                    net.C[o][j] = y[o];
            }
            for (int j = 0; j < inputs; ++j)
            {
                std::fill (x, x + Network::kMaxStates, 0.0);
                std::fill (u, u + Network::kMaxInputs, 0.0);
                u[j] = 1.0;
                eval (x, u, dx, y);
                for (int i = 0; i < states; ++i)
                    net.B[i][j] = dx[i];
                for (int o = 0; o < outputs; ++o)
                    net.D[o][j] = y[o];
            }
            return net;
        }
    }

    Network tapNetwork (double resonance, double r97)
    {
        double lower, upper;                      // wiper to ground, wiper to Q19's side
        potHalves (kVR4, resonance, lower, upper);
        const double rQ18 = kBetaNpn * (kR94 * (r97 + kR98) / (kR94 + r97 + kR98));   // Q18's input resistance
        const double sq = 1.0 / kR67 + 1.0 / kR99 + 1.0 / rQ18;
        const double al = (1.0 / kR67) / sq, be = (1.0 / kR99) / sq;                  // base = al * n133 + be * n132
        const double sig = 1.0 / kR121 + 1.0 / kR122 + 1.0 / kR124;
        const double b1 = (1.0 / kR121) / sig, b2 = (1.0 / kR122) / sig;

        return probe (5, 1, 2, [=] (const double* x, const double* u, double* dx, double* y)
        {
            const double n27 = u[0] - x[0];
            const double n26 = (n27 / upper + (x[1] * (1.0 - al) + be * x[4]) / kR67 + (x[3] * (1.0 - b2) + b1 * (n27 - x[2])) / kR122)
                / (1.0 / upper + 1.0 / lower + (1.0 - al) / kR67 + (1.0 - b2) / kR122);
            const double n133 = n26 - x[1];
            const double n131 = al * n133 + be * x[4];
            const double n25 = n27 - x[2], n21 = n26 - x[3];
            const double n623 = b1 * n25 + b2 * n21;
            const double iC21 = (n25 - n623) / kR121, iC20 = (n21 - n623) / kR122;
            const double iC15 = (n133 - n131) / kR67, iC14 = (n27 - n26) / upper + iC21;
            const double iC22 = (n131 - x[4]) / kR99 - x[4] / kR66;
            dx[0] = iC14 / kC14;
            dx[1] = iC15 / kC15;
            dx[2] = iC21 / kC21;
            dx[3] = iC20 / kC20;
            dx[4] = iC22 / kC22;
            y[0] = n131;
            y[1] = n623;
        });
    }

    Network inputNetwork (double r62, double r97)
    {
        return probe (3, 2, 1, [=] (const double* x, const double* u, double* dx, double* y)
        {
            const double n125 = x[1], n128 = u[1] - x[2];
            const double n60 = (n128 / r97 + n125 / kR98) / (1.0 / r97 + 1.0 / kR98);
            const double n124 = ((u[0] - x[0]) / r62 + n125 / kR70) / (1.0 / r62 + 1.0 / kR70);
            const double i17 = (n124 - n125) / kR70, i23 = (n128 - n60) / r97;
            const double i16 = i17 + (n60 - n125) / kR98 - n125 / kR68;
            dx[0] = i17 / kC17;
            dx[1] = i16 / kC16;
            dx[2] = i23 / kC23;
            y[0] = n124 - n60;
        });
    }
}
