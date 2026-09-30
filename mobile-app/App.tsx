import { StatusBar } from 'expo-status-bar';
import { StyleSheet, Text, View, Pressable } from 'react-native';
import { useState } from 'react';


export default function App() {

const [commandLog, setCommandLog] = useState('> IDLE - no current action');
  const sendForwardCommand = () => {
  console.log('FORWARD ACTIVE');
  setCommandLog('> FORWARD ACTIVE');
};

  const sendBrakeCommand = () => {
  console.log('BRAKE ACTIVE');
  setCommandLog('> BRAKE ACTIVE');
};

const sendIdleCommand = () => {
  console.log('IDLE - no current action');
  setCommandLog('> IDLE - no current action');
};

  return (
  <View style={styles.container}>
<Text style={styles.title}>Electric Skateboard Controller</Text>
    <Pressable
  style={({ pressed }) => [
    styles.forwardButton,
    pressed && styles.buttonPressed,
  ]}
  onPressIn={sendForwardCommand}
  onPressOut={sendIdleCommand}
>
      <Text style={styles.arrow}>▲</Text>
      <Text style={styles.buttonText}>FORWARD</Text>
    </Pressable>

    <Pressable
  style={({ pressed }) => [
    styles.brakeButton,
    pressed && styles.buttonPressed,
  ]}
  onPressIn={sendBrakeCommand}
  onPressOut={sendIdleCommand}
> 
      <Text style={styles.arrow}>▼</Text>
      <Text style={styles.buttonText}>BRAKE</Text>
    </Pressable>

    <View style={styles.logBox}>
      <Text style={styles.logTitle}>COMMAND LOG</Text>
      <Text style={styles.logText}>{commandLog}</Text>
    </View> 

    <StatusBar style="auto" />
  </View>
);
}

const styles = StyleSheet.create({
  container: {
    flex: 1,
    backgroundColor: '#fff',
    alignItems: 'center',
    justifyContent: 'center',
  },
  forwardButton: {
  marginTop: 40,
  width: 260,
  height: 220,
  borderRadius: 25,
  backgroundColor: '#2ecc71',
  alignItems: 'center',
  justifyContent: 'center',
},

brakeButton: {
  marginTop: 25,
  width: 260,
  height: 220,
  borderRadius: 25,
  backgroundColor: '#e74c3c',
  alignItems: 'center',
  justifyContent: 'center',
},

arrow: {
  fontSize: 100,
},

buttonText: {
  fontSize: 32,
  fontWeight: 'bold',
},
logBox: {
  marginTop: 25,
  width: 300,
  padding: 15,
  backgroundColor: '#1e1e1e',
  borderRadius: 10,
},

logTitle: {
  color: '#ffffff',
  fontSize: 14,
  fontWeight: 'bold',
  marginBottom: 10,
},

logText: {
  color: '#00ff00',
  fontSize: 16,
},
buttonPressed: {
  opacity: 0.6,
  transform: [{ scale: 0.95 }],
},
title: {
  fontSize: 30,
  fontWeight: 'bold',
  textAlign: 'center',
},
});
