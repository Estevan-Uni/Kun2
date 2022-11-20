def add_iniMsg(ini,id,A_c,A_k):
    ini.write("[Robot")
    ini.write(str(id))
    ini.write("]\n")
    
    ini.write("CHIP_A = ")
    ini.write(str(A_c[0]))
    ini.write("\n")
    
    ini.write("CHIP_B = ")
    ini.write(str(A_c[1]))
    ini.write("\n")
    
    ini.write("CHIP_C = ")
    ini.write(str(A_c[2]))
    ini.write("\n")
    
    ini.write("CHIP_MAX = 127 \nCHIP_MIN = 0 \n")
    
    ini.write("FLAT_A = ")
    ini.write(str(A_k[0]))
    ini.write("\n")
    
    ini.write("FLAT_B = ")
    ini.write(str(A_k[1]))
    ini.write("\n")
    
    ini.write("FLAT_C = ")
    ini.write(str(A_k[2]))
    ini.write("\n")
    
    ini.write("FLAT_MAX = 127 \nFLAT_MIN = 0 \n")
    ini.write("\n")
    pass

#kick === flat!
# f.write(str(i))
# f.write(" car chip ax2+bx+c = y,a,b,c is")
# f.write(str(A_chip[i]))
# f.write("\n")
# f.write(str(i))
# f.write(" car kick ax2+bx+c = y,a,b,c is")
# f.write(str(A_kick[i]))
# f.write("\n")

# [Robot0]
# CHIP_A = 9.526e-07
# CHIP_B = 0.003582
# CHIP_C = 53.57
# CHIP_MAX = 127
# CHIP_MIN = 0
# FLAT_A = 1.4566487673292598e-06
# FLAT_B = 0.0035590400541900997
# FLAT_C = 24.189162460093392
# FLAT_MAX = 127
# FLAT_MIN = 25
# OPEN_SPEED = 0.881708433382138
