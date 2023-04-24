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
    PATH = '' # ZBin/data/level_of_kick/
    flat_rst = np.zeros((CAR_NUM, 3))
    chip_rst = np.zeros((CAR_NUM, 3))
    speed_rst = np.zeros((CAR_NUM, 2))
    ini = open(PATH + "test.ini",mode="w",encoding = "utf-8")

    ## flat
    ys, xs, ids = read_data_flat(PATH + "data_online.txt") # not online in fact
    data = [[] for i in range(CAR_NUM)]
    for x, y, id in zip(xs, ys, ids):
        data[int(id)].append([x, y])
    for i in range(CAR_NUM):
        if len(data[i])<3:
            continue
        x, y = zip(*data[i])
        a, b, c = fit(np.array(y), np.array(x))
        print(f'[flat] id: {i}, a: {a}, b: {b}, c: {c}')
        flat_rst[i] = [a, b, c]

    # plot
    plt.figure()
    for i in range(CAR_NUM):
        plt.subplot(4, 4, i+1)
        if len(data[i])<3:
            continue
        x, y = zip(*data[i])
        plt.plot(x, y, 'o', label=f'id: {i}')
        plt.plot(x, flat_rst[i][0]*np.array(x)**2 + flat_rst[i][1]*np.array(x) + flat_rst[i][2], label=f'id: {i}')
    plt.suptitle('flat')

    ## chip
    ys, xs, ids = read_data_chip(PATH + "data_chip.txt") # not online in fact
    data = [[] for i in range(CAR_NUM)]
    for x, y, id in zip(xs, ys, ids):
        data[int(id)].append([x, y])
    for i in range(CAR_NUM):
        if len(data[i])<3:
            continue
        x, y = zip(*data[i])
        a, b, c = fit(np.array(y), np.array(x))
        print(f'[chip] id: {i}, a: {a}, b: {b}, c: {c}')
        chip_rst[i] = [a, b, c]
    # plot
    plt.figure()
    for i in range(CAR_NUM):
        plt.subplot(4, 4, i+1)
        if len(data[i])<3:
            continue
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
    for i in range(CAR_NUM):
        if len(data[i])<3:
            continue
        x, y = zip(*data[i])
        # k = fit_speed(np.array(y), np.array(x))
        # print(f'[speed] id: {i}, k: {k}')
        # speed_rst[i] = k
        if i == 2:
            #get last 1/4 data
            a, b = fit_speed(np.array(y[-len(y)//4:]), np.array(x[-len(x)//4:]))
        else:
            a, b = fit_speed(np.array(y), np.array(x))
        print(f'[speed] id: {i}, a: {a}, b: {b}')
        speed_rst[i] = [a, b]
    
    # plot
    plt.figure()
    for i in range(CAR_NUM):
        plt.subplot(4, 4, i+1)
        if len(data[i])<3:
            continue
        x, y = zip(*data[i])
        plt.plot(x, y, 'o', label=f'id: {i}')
        plt.plot(x, speed_rst[i][0]*np.array(x)*np.array(x) + speed_rst[i][1]*np.array(x), label=f'id: {i}')
    plt.suptitle('speed')

    # save
    for i in range(CAR_NUM):
        add_iniMsg(ini,i,chip_rst[i],flat_rst[i],speed_rst[i])

    ini.close()
    
    plt.show()