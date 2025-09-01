print("准备转化")
with open('./img4.txt', 'r', encoding='utf-8') as f:
    data = f.read()
    print(data[:10])
    i = 0
    with open('./img4_udp.txt', 'w',encoding='utf-8') as udpF:
        for c in data:
            if  0 == i:
                udpF.write("00 ")    
                udpF.write(c)
            else:
                udpF.write(c)
                
                if 8 == i:
                    i = 0
                    continue
            i+=1

        udpF.close()
f.close()

print("转化完毕")