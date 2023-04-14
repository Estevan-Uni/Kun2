def add_iniMsg(ini,id,A_c,A_k,A_s=[1]):
# def add_iniMsg(ini,id,A_c,A_k,A_s=[0,1,0]):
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

    ini.write("OPEN_SPEED = ")
    ini.write(str(A_s[0]))
    ini.write("\n")

    # ini.write("SPEED_A = ")
    # ini.write(str(A_s[0]))
    # ini.write("\n")
    
    # ini.write("SPEED_B = ")
    # ini.write(str(A_s[1]))
    # ini.write("\n")
    
    # ini.write("SPEED_C = ")
    # ini.write(str(A_s[2]))
    # ini.write("\n")
    ini.write("\n")
