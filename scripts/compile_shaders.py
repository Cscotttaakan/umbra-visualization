import os
shader_dir = "../shaders/"
for shader in os.listdir(shader_dir):
    if ".spv" not in shader:
        print("Processing {}.".format(shader))
        words = shader.split('.')
        name = words[0]
        name_type = words[1]
        command = "glslc {}{} -o {}{}{}.spv".format(shader_dir,shader,shader_dir,name,name_type)
        os.system(command)
        print("\n\n")



    
