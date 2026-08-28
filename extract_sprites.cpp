#include <iostream>

#include <glm/glm.hpp>
#include "load_save_png.hpp"

int main(int argc, char **argv)
{
    try
    {
        // load the png
        std::string filename;

        for (int i = 0; i < argc; i++)
        {
            if (*argv[i] == 'f')
            {
                if (i + 1 < argc)
                {
                    filename = argv[i + 1];
                    i++;
                }
                else
                {
                    std::cerr << "Error: file not provided." << '\n';
                }
            }
        }

        glm::uvec2 size;
        std::vector< glm::u8vec4 > png;
        load_png(filename, &size, &png, LowerLeftOrigin);
        
        std::cout << "png loaded with length: " << png.size() <<  std::endl;
    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    
    return 0;
    
}   // end of main