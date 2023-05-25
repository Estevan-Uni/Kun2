import numpy as np
from ini_outout import add_iniMsg
import matplotlib.pyplot as plt

# this file is used to fit the data 
# (expected ball speed/pos -> kick level command; expected speed -> speed command) 
# and output the ini file

# save data in openspeed.cpp and zautoshootfit.cpp
# fitted param used in actionmodule.cpp(in athena)

# read data from file
def read_data_flat(filename):
    """Read data from file: y, x, id: send_power, ball_speed, id"""
    data = np.loadtxt(filename)
    return data[:,0], data[:,1], data[:,2]

def read_data_chip(filename):
    """Read data from file: id, send_power, ball_pos -> y, x, id"""
    data = np.loadtxt(filename)
    return data[:,1], data[:,2], data[:,0]

def read_data_speed(filename):
    """Read data from file: id, send_speed, car_speed"""
    data = np.loadtxt(filename)
    return data[:,1], data[:,2], data[:,0]

# fit a Quadratic function to the data
def fit(y, x):
    """Fit a quadratic function to the data"""
    A = np.vstack([x**2, x, np.ones(len(x))]).T
    return np.linalg.lstsq(A, y, rcond=None)[0]

def fit_speed(y, x):
    """Fit a crossing origin function to the data"""
    # A = np.vstack([x]).T
    A = np.vstack([x**2, x]).T
    return np.linalg.lstsq(A, y, rcond=None)[0]

if __name__ == "__main__":

    ## init
    CAR_NUM = 16
    MIN_DATA_NUM = 5
    PATH = 'ZBin/data/level_of_kick/' # ZBin/data/level_of_kick/
    flat_rst_low = np.zeros((CAR_NUM, 3)) # low speed
    flat_rst_high = np.zeros((CAR_NUM, 3)) # high speed
    chip_rst = np.zeros((CAR_NUM, 3))
    speed_rst = np.zeros((CAR_NUM, 2))
    ini = open(PATH + "test.ini",mode="w",encoding = "utf-8")
    ini_low = open(PATH + "test_low.ini",mode="w",encoding = "utf-8")

    ## flat
    ys, xs, ids = read_data_flat(PATH + "data_online.txt") # not online in fact
    data_low = [[] for i in range(CAR_NUM)] # low speed
    data_high = [[] for i in range(CAR_NUM)] # high speed
    for x, y, id in zip(xs, ys, ids):
        if x <= 2000:# low speed
            data_low[int(id)].append([x, y])
        else:
            data_high[int(id)].append([x, y])
    
    # fit
    for i in range(CAR_NUM):
        if len(data_low[i])<MIN_DATA_NUM:
            continue
        x, y = zip(*data_low[i])
        a, b, c = fit(np.array(y), np.array(x))
        # if i==5 or i==10 or i==14:
            # c = c - 8
        print(f'[flat_low] id: {i}, a: {a}, b: {b}, c: {c}')
        flat_rst_low[i] = [a, b, c]

    for i in range(CAR_NUM):
        if len(data_high[i])<MIN_DATA_NUM:
            continue
        x, y = zip(*data_high[i])
        a, b, c = fit(np.array(y), np.array(x))
        if i==5 or i==9:
            c = c - 10
        if i == 10:
            b = b - 0.001
            c = c - 5
        if i == 14:
            c = c - 12
        if i == 0:
            b = b - 0.001
            c = c - 5
        if i == 1:
            b = b - 0.0015
            c = c - 15
        if i == 3:
            c = c - 10
        if i == 2:
            b = b - 0.0012
            c = c - 15
        
        print(f'[flat_high] id: {i}, a: {a}, b: {b}, c: {c}')
        flat_rst_high[i] = [a, b, c]
    
    # fix if no data
    for i in range(CAR_NUM):
        if len(data_low[i])<MIN_DATA_NUM and len(data_high[i])<MIN_DATA_NUM:
            continue
        if len(data_low[i])<MIN_DATA_NUM and len(data_high[i])>=MIN_DATA_NUM:
            flat_rst_low[i] = flat_rst_high[i]
        if len(data_low[i])>=MIN_DATA_NUM and len(data_high[i])<MIN_DATA_NUM:
            flat_rst_high[i] = flat_rst_low[i]
    
    # plot
    plt.figure()
    for i in range(CAR_NUM):
        plt.subplot(4, 4, i+1)
        if len(data_low[i])>=MIN_DATA_NUM:
            data_low[i] = sorted(data_low[i], key=lambda x: x[0])
            x, y = zip(*data_low[i])
            plt.plot(x, y, 'o', label=f'id: {i}')
            plt.plot(x, flat_rst_low[i][0]*np.array(x)**2 + flat_rst_low[i][1]*np.array(x) + flat_rst_low[i][2], label=f'id: {i}')
        if len(data_high[i])>=MIN_DATA_NUM:
            data_high[i] = sorted(data_high[i], key=lambda x: x[0])
            x, y = zip(*data_high[i])
            plt.plot(x, y, 'o', label=f'id: {i}')
            plt.plot(x, flat_rst_high[i][0]*np.array(x)**2 + flat_rst_high[i][1]*np.array(x) + flat_rst_high[i][2], label=f'id: {i}')
    plt.suptitle('flat')

    ## chip
    ys, xs, ids = read_data_chip(PATH + "data_chip.txt") # not online in fact
    data = [[] for i in range(CAR_NUM)]
    for x, y, id in zip(xs, ys, ids):
        data[int(id)].append([x, y])
    
    #fit  
    for i in range(CAR_NUM):
        if len(data[i])<3:
            continue
        x, y = zip(*data[i])
        a, b, c = fit(np.array(y), np.array(x))
        if i == 1:
            b = b - 0.001
            c = c - 9
        # if i == 0:
            # c = c - 7
        if i == 9:
            c = c - 5
        if i == 14:
            c = c - 20
        print(f'[chip] id: {i}, a: {a}, b: {b}, c: {c}')
        chip_rst[i] = [a, b, c]

    # sort and plot
    plt.figure()
    for i in range(CAR_NUM):
        plt.subplot(4, 4, i+1)
        if len(data[i])<3:
            continue
        data[i] = sorted(data[i], key=lambda x: x[0])
        x, y = zip(*data[i])
        plt.plot(x, y, 'o', label=f'id: {i}')
        plt.plot(x, chip_rst[i][0]*np.array(x)**2 + chip_rst[i][1]*np.array(x) + chip_rst[i][2], label=f'id: {i}')
    plt.suptitle('chip')

    ## speed
    ys, xs, ids = read_data_speed(PATH + "Speedconstant.txt") # not online in fact
    data = [[] for i in range(CAR_NUM)]
    for x, y, id in zip(xs, ys, ids):
        if x < 0.9 * y or x > 1.1 * y:
            continue
        data[int(id)].append([x, y])

    # fit
    for i in range(CAR_NUM):
        if len(data[i])<3:
            continue
        x, y = zip(*data[i])

        # k = fit_speed(np.array(y), np.array(x))
        # print(f'[speed] id: {i}, k: {k}')
        # speed_rst[i] = k

        # special case
        if i == 2:
            #get last 1/4 data
            a, b = fit_speed(np.array(y[-len(y)//4:]), np.array(x[-len(x)//4:]))
        else:
            a, b = fit_speed(np.array(y), np.array(x))
        print(f'[speed] id: {i}, a: {a}, b: {b}')
        speed_rst[i] = [a, b]
    
    # sort and plot
    plt.figure()
    for i in range(CAR_NUM):
        plt.subplot(4, 4, i+1)
        if len(data[i])<3:
            continue
        data[i] = sorted(data[i], key=lambda x: x[0])
        x, y = zip(*data[i])
        plt.plot(x, y, 'o', label=f'id: {i}')
        plt.plot(x, speed_rst[i][0]*np.array(x)*np.array(x) + speed_rst[i][1]*np.array(x), label=f'id: {i}')
    plt.suptitle('speed')

    # save
    for i in range(CAR_NUM):
        add_iniMsg(ini,i,chip_rst[i],flat_rst_high[i],speed_rst[i])
    for i in range(CAR_NUM):
        add_iniMsg(ini_low,i,chip_rst[i],flat_rst_low[i],speed_rst[i])

    ini.close()
    ini_low.close()

    plt.show()