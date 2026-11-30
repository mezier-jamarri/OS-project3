#ifndef LIST_H
#define LIST_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

struct user_ref;
struct room_node;

struct node {
   char username[30];
   int socket;
   struct user_ref *dms;
   struct node *next;
};

struct user_ref {
   struct node *user;
   struct user_ref *next;
};

struct room_node {
   char name[30];
   struct user_ref *users;
   struct room_node *next;
};

/////////////////// USERLIST //////////////////////////
struct node* insertFirstU(struct node *head, int socket, char *username);
struct node* findU(struct node *head, char *username);
struct node* findSocketU(struct node *head, int socket);
struct node* deleteSocketU(struct node *head, int socket);
void destroyU(struct node *head);

/////////////////// ROOMLIST //////////////////////////
struct room_node* createRoom(struct room_node *rhead, char *name);
struct room_node* findRoom(struct room_node *rhead, char *name);
bool isUserInRoom(struct room_node *room, struct node *user);
void addUserToRoom(struct room_node *room, struct node *user);
void removeUserFromRoom(struct room_node *room, struct node *user);
void removeUserFromAllRooms(struct room_node *rhead, struct node *user);
bool shareRoom(struct room_node *rhead, struct node *u1, struct node *u2);
void destroyRooms(struct room_node *rhead);

/////////////////// DIRECT MESSAGES ///////////////////
bool isDMConnected(struct node *u1, struct node *u2);
void addDM(struct node *u1, struct node *u2);
void removeDM(struct node *u1, struct node *u2);
void removeAllDMs(struct node *head, struct node *user);

#endif