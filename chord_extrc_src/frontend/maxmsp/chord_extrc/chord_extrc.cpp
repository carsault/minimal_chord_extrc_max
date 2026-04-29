/// @file
///    @ingroup     minexamples
///    @copyright    Copyright 2018 The Min-DevKit Authors. All rights reserved.
///    @license    Use of this source code is governed by the MIT License found in the License.md file.

#include "c74_min.h"
#include <list>
//#include <iostream>
//#include <memory>


#include <torch/script.h>
#include <string>
#include <sstream>
#include <vector>
#include <iostream>
#include <iomanip>
#include <cmath>
#include <algorithm>



using namespace c74::min;


class chord_extrc_extractor_cqt : public object<chord_extrc_extractor_cqt> {
public:
    MIN_DESCRIPTION    {"Post to the Max Console."};
    MIN_TAGS        {"utilities"};
    MIN_AUTHOR        {"Cycling '74"};
    MIN_RELATED        {"print, jit.print, dict.print"};

    inlet<>  left    { this, "(bang) post greeting to the max console" };
    outlet<> output    { this, "(anything) output the message which is posted to the max console" };
    
    // init
    std::vector<atoms> vect_cqt;
    std::vector<atoms> vect_cqt_norm;
    string folder = "models/modelSave211201/a0_ACE_123456_cnn/a0_ACE_123456_cnn";
    string model_folder;
    string dict_folder;
    torch::jit::script::Module module;
    
    
    // utility function to open chord dictionary
    bool getFileContent(std::string fileName, std::vector<std::string> & vecOfStrs)
    {
        // Open the File
        std::ifstream in(fileName.c_str());
        // Check if object is valid
        if(!in)
        {
            std::cerr << "Cannot open the File : "<<fileName<<std::endl;
            return false;
        }
        std::string str;
        // Read the next line from File untill it reaches the end.
        while (std::getline(in, str))
        {
            // Line contains string of length > 0 then save it in vector
            if(str.size() > 0)
                vecOfStrs.push_back(str);
        }
        //Close The File
        in.close();
        return true;
    }

    bool fileExists(const std::string& fileName)
    {
        std::ifstream in(fileName.c_str());
        return in.good();
    }

    // Normalize one CQT frame so model input is less sensitive to input gain.
    void normalizeCqtFrame(atoms& frame)
    {
        float max_val = 0.0f;
        for (size_t i = 0; i < frame.size(); ++i) {
            float v = 0.0f;
            try {
                v = float(frame[i]);
            } catch (...) {
                v = 0.0f;
            }
            if (!std::isfinite(v) || v < 0.0f) {
                v = 0.0f;
            }
            // Log compression to reduce dynamic range.
            v = std::log1p(v);
            frame[i] = v;
            if (v > max_val) {
                max_val = v;
            }
        }

        if (max_val <= 1e-12f || !std::isfinite(max_val)) {
            return;
        }

        for (size_t i = 0; i < frame.size(); ++i) {
            float v = 0.0f;
            try {
                v = float(frame[i]);
            } catch (...) {
                v = 0.0f;
            }
            if (!std::isfinite(v)) {
                v = 0.0f;
            }
            frame[i] = v / max_val;
        }
    }
        
    
    message<> list { this, "list", "CQT frame list",
        MIN_FUNCTION {    // save the CQT for each frame
            constexpr size_t expected_bins = 105;
            atoms result(expected_bins);
            float y = 0.0f;
            int n_v = vect_cqt.size();

            // In legacy ACE patches, a model prefix can be appended after the 105 CQT values.
            size_t numeric_count = args.size();
            if (args.size() == expected_bins + 1) {
                try {
                    folder = std::string(args[expected_bins]);
                } catch (...) {
                    // Keep previously configured folder if cast fails.
                }
                numeric_count = expected_bins;
            }

            if (numeric_count < expected_bins) {
                output.send("error: CQT frame has fewer than 105 bins.");
                return {};
            }

            // Parse exactly 105 bins from the beginning of the list.
            for (size_t i = 0; i < expected_bins; ++i) {
                try {
                    y = float(args[i]);
                } catch (...) {
                    output.send("error: non-numeric value in CQT frame.");
                    return {};
                }
                if (!std::isfinite(y)) {
                    y = 0.0f;
                }
                result[i] = y;
            }

            normalizeCqtFrame(result);
            
            if (n_v > 10000) {
              vect_cqt.erase(vect_cqt.begin());
            }
            vect_cqt.push_back(result);
            return {};
        }
    };
    
    
    
 
    message<> set_folder { this, "folder", "Set folder containing traced_model.pt and _listChord.txt",
        MIN_FUNCTION {
            if (args.size() < 1) {
                output.send("error: folder message expects one path argument.");
                return {};
            }
            folder = std::string(args[0]);
            output.send("ok: model folder set");
            return {};
        }
    };

    
    // respond to the bang message to do something
    message<> bang { this, "bang", "Post the extracted chord between this bang and the previous one.",
        MIN_FUNCTION {
            try {

            string add("traced_model.pt");
            model_folder = "";
            model_folder.append(folder);
            model_folder.append(add);
            if (folder.empty()) {
                output.send("error: model folder is empty. Send a list containing the model folder first.");
                return {};
            }

            if (!fileExists(model_folder)) {
                output.send("error: traced_model.pt not found in provided folder.");
                return {};
            }
            module = torch::jit::load(model_folder);
            
            //load chord dict
            std::vector<std::string> vecOfStr;
            
            // Get the contents of listChord in a vector
            string add_dict("_listChord.txt");
            dict_folder = "";
            dict_folder.append(folder);
            dict_folder.append(add_dict);
            bool list_chord = getFileContent(dict_folder, vecOfStr);
            if (!list_chord || vecOfStr.empty()) {
                output.send("error: _listChord.txt missing or empty.");
                return {};
            }

            //create input tensor
            std::vector<torch::jit::IValue> inputs;
            auto tensor = torch::empty(1 * 1 * 15 * 105);
            float* data = tensor.data<float>();
            int n_v = vect_cqt.size();
            atoms       result;
            double mean = 0.0;
            double prev = 0.0;
        
            //if no cqt before
            if (vect_cqt.empty())
            {
                inputs.push_back(torch::zeros({1,1,105,15}));
            }
            //else
            else
            {
                result = atoms(vect_cqt[0].size());
                // compute mean of the CQT
                for (auto i = 0; i < vect_cqt[0].size(); ++i) {
                    mean = 0.0;
                    for (auto j = 0; j < n_v; ++j){
                        prev = vect_cqt[j][i];
                        mean = mean + prev;
                    }
                    mean = mean/n_v;
                    if (!std::isfinite(mean)) {
                        mean = 0.0;
                    }
                    result[i] = mean;
                }
                
                // iteration to copy 15 times the CQT frames
                for (auto k = 0; k < vect_cqt[0].size(); ++k) {
                    for (auto i = 0; i < 15; ++i) {
                        *data++ = result[k];
                    }
                }

                // change the view to fit the model
                auto tmg  = tensor.view({1,1,105,15});
                inputs.push_back(tmg);
            }
                
            // forward to the model
            at::Tensor out_mod = module.forward(inputs).toTensor();
            
            // initialisation to output as a string
            std::ostringstream ss;
            std::string s;
            std::vector<float> vect_out;
            
            
            
            // get the probility vector
            //for (int i=0; i<25; ++i)
            for (int i=0; i<vecOfStr.size(); ++i)
            {
                float v = (*(out_mod.data_ptr<float>()+i));
                if (!std::isfinite(v)) {
                    v = 0.0f;
                }
                vect_out.push_back(v);
            }
            
            int i;
            double m, sum, constant;

            // get softmax of the prob vector
            m = -INFINITY;
            for (i = 0; i < vecOfStr.size(); ++i) {
                if (std::isfinite(vect_out[i]) && m < vect_out[i]) {
                    m = vect_out[i];
                }
            }
            if (!std::isfinite(m)) {
                m = 0.0;
            }

            sum = 0.0;
            for (i = 0; i < vecOfStr.size(); ++i) {
                double t = exp(vect_out[i] - m);
                if (std::isfinite(t)) {
                    sum += t;
                }
            }

            if (!std::isfinite(sum) || sum <= 0.0) {
                // Fallback to a safe uniform distribution.
                float uniform = 1.0f / float(vecOfStr.size());
                for (i = 0; i < vecOfStr.size(); ++i) {
                    vect_out[i] = uniform;
                }
            } else {
                constant = m + log(sum);
                for (i = 0; i < vecOfStr.size(); ++i) {
                    double p = exp(vect_out[i] - constant);
                    vect_out[i] = std::isfinite(p) ? float(p) : 0.0f;
                }
            }
                
            // send the results
            for (int i=0; i<vecOfStr.size(); ++i)
            {
                ss << vect_out[i];
                ss << " ";
            }
                
            

            // get the correct chord
            int maxElementIndex = std::max_element(vect_out.begin(),vect_out.end()) - vect_out.begin();
            ss << maxElementIndex;
            ss << " ";
            //float chord = list_chord[maxElementIndex];
            ss << vecOfStr[maxElementIndex];
            output.send(ss.str());       // send out our outlet
                
            // clean the cqt vectore
            for (auto k = 0; k < n_v; ++k) {
                vect_cqt.erase(vect_cqt.begin());
            }
            } catch (const std::exception& e) {
                std::string err("error: ");
                err += e.what();
                output.send(err);
            } catch (...) {
                output.send("error: unknown exception in chord_extrc bang");
            }
            return {};
        }
    };
            
};


MIN_EXTERNAL(chord_extrc_extractor_cqt);
