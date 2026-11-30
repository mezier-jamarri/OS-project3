#include "list.h"

/////////////////// USERLIST //////////////////////////

struct node* insertFirstU(struct node *head, int socket, char *username) {
   if (findU(head, username) == NULL) {
       struct node *link = (struct node*) malloc(sizeof(struct node));
       link->socket = socket;
       strncpy(link->username, username, sizeof(link->username) - 1);
       link->username[sizeof(link->username) - 1] = '\0';
       link->dms = NULL;
       link->next = head;
       head = link;
   } else {
       printf("Duplicate: %s\n", username);
   }
   return head;
}

struct node* findU(struct node *head, char *username) {
   struct node *current = head;
   while (current != NULL) {
       if (strcmp(current->username, username) == 0) {
           return current;
       }
       current = current->next;
   }
   return NULL;
}

struct node* findSocketU(struct node *head, int socket) {
   struct node *current = head;
   while (current != NULL) {
       if (current->socket == socket) {
           return current;
       }
       current = current->next;
   }
   return NULL;
}

struct node* deleteSocketU(struct node *head, int socket) {
   struct node *curr = head;
   struct node *prev = NULL;
   while (curr != NULL) {
       if (curr->socket == socket) {
           if (prev == NULL) {
               head = curr->next;
           } else {
               prev->next = curr->next;
           }
           struct user_ref *dm = curr->dms;
           while (dm != NULL) {
               struct user_ref *tmp = dm;
               dm = dm->next;
               free(tmp);
           }
           free(curr);
           return head;
       }
       prev = curr;
       curr = curr->next;
   }
   return head;
}

void destroyU(struct node *head) {
   struct node *curr = head;
   while (curr != NULL) {
       struct node *next = curr->next;
       struct user_ref *dm = curr->dms;
       while (dm != NULL) {
           struct user_ref *tmp = dm;
           dm = dm->next;
           free(tmp);
       }
       free(curr);
       curr = next;
   }
}

/////////////////// ROOMLIST //////////////////////////

struct room_node* createRoom(struct room_node *rhead, char *name) {
   if (findRoom(rhead, name) != NULL) {
       return rhead;
   }
   struct room_node *room = (struct room_node*) malloc(sizeof(struct room_node));
   strncpy(room->name, name, sizeof(room->name) - 1);
   room->name[sizeof(room->name) - 1] = '\0';
   room->users = NULL;
   room->next = rhead;
   return room;
}

struct room_node* findRoom(struct room_node *rhead, char *name) {
   struct room_node *curr = rhead;
   while (curr != NULL) {
       if (strcmp(curr->name, name) == 0) {
           return curr;
       }
       curr = curr->next;
   }
   return NULL;
}

bool isUserInRoom(struct room_node *room, struct node *user) {
   if (room == NULL || user == NULL) return false;
   struct user_ref *curr = room->users;
   while (curr != NULL) {
       if (curr->user == user) return true;
       curr = curr->next;
   }
   return false;
}

void addUserToRoom(struct room_node *room, struct node *user) {
   if (room == NULL || user == NULL || isUserInRoom(room, user)) return;
   struct user_ref *ref = (struct user_ref*) malloc(sizeof(struct user_ref));
   ref->user = user;
   ref->next = room->users;
   room->users = ref;
}

void removeUserFromRoom(struct room_node *room, struct node *user) {
   if (room == NULL || user == NULL) return;
   struct user_ref *curr = room->users;
   struct user_ref *prev = NULL;
   while (curr != NULL) {
       if (curr->user == user) {
           if (prev == NULL) {
               room->users = curr->next;
           } else {
               prev->next = curr->next;
           }
           free(curr);
           return;
       }
       prev = curr;
       curr = curr->next;
   }
}

void removeUserFromAllRooms(struct room_node *rhead, struct node *user) {
   struct room_node *curr = rhead;
   while (curr != NULL) {
       removeUserFromRoom(curr, user);
       curr = curr->next;
   }
}

bool shareRoom(struct room_node *rhead, struct node *u1, struct node *u2) {
   struct room_node *curr = rhead;
   while (curr != NULL) {
       if (isUserInRoom(curr, u1) && isUserInRoom(curr, u2)) {
           return true;
       }
       curr = curr->next;
   }
   return false;
}

void destroyRooms(struct room_node *rhead) {
   struct room_node *curr = rhead;
   while (curr != NULL) {
       struct room_node *next = curr->next;
       struct user_ref *u = curr->users;
       while (u != NULL) {
           struct user_ref *tmp = u;
           u = u->next;
           free(tmp);
       }
       free(curr);
       curr = next;
   }
}

/////////////////// DIRECT MESSAGES ///////////////////

bool isDMConnected(struct node *u1, struct node *u2) {
   if (u1 == NULL || u2 == NULL) return false;
   struct user_ref *curr = u1->dms;
   while (curr != NULL) {
       if (curr->user == u2) return true;
       curr = curr->next;
   }
   return false;
}

static void addOneWayDM(struct node *from, struct node *to) {
   if (isDMConnected(from, to)) return;
   struct user_ref *ref = (struct user_ref*) malloc(sizeof(struct user_ref));
   ref->user = to;
   ref->next = from->dms;
   from->dms = ref;
}

static void removeOneWayDM(struct node *from, struct node *to) {
   struct user_ref *curr = from->dms;
   struct user_ref *prev = NULL;
   while (curr != NULL) {
       if (curr->user == to) {
           if (prev == NULL) {
               from->dms = curr->next;
           } else {
               prev->next = curr->next;
           }
           free(curr);
           return;
       }
       prev = curr;
       curr = curr->next;
   }
}

void addDM(struct node *u1, struct node *u2) {
   if (u1 == NULL || u2 == NULL || u1 == u2) return;
   addOneWayDM(u1, u2);
   addOneWayDM(u2, u1);
}

void removeDM(struct node *u1, struct node *u2) {
   if (u1 == NULL || u2 == NULL) return;
   removeOneWayDM(u1, u2);
   removeOneWayDM(u2, u1);
}

void removeAllDMs(struct node *head, struct node *user) {
   struct node *curr = head;
   while (curr != NULL) {
       if (curr != user) {
           removeOneWayDM(curr, user);
       }
       curr = curr->next;
   }
}