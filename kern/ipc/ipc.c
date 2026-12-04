/*
 * ipc.c
 *
 *  Created on: Sep 28, 2026
 *      Author: HP
 */
#include <kern/ipc/ipc.h>
#include <kern/mem/kheap.h>
#include <inc/error.h>
#include <kern/proc/user_environment.h>
#include <kern/cpu/cpu.h>
#include <kern/cpu/sched.h>
struct kspinlock mailbox_list_lk;
//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
/******************************************************************************/
//TODO: [PROJECT'26.IM#5] IPC#2 - [0] GIVEN FUNCTIONS
//=============================
// [1] Allocate MailboxHandle:
//=============================
//Allocate MailboxHandle object from the local storage of the given env
//Return:
//	a) if found: new MailboxHandle object
//	b) else: NULL
struct MailboxHandle* allocate_mailbox_handle(struct Env* e)
{
	struct MailboxHandle* handle = LIST_FIRST(&(e->__fmbhl__));
	if (handle == NULL) return NULL;
	LIST_REMOVE(&(e->__fmbhl__), handle);
	return handle;
}
//===========================
// [2] Free MailboxHandle:
//===========================
//Free MailboxHandle object by adding it to the local storage of the given env
void free_mailbox_handle(struct Env* e, struct MailboxHandle* mailboxHandle)
{
	if (mailboxHandle == NULL) return ;
	memset(mailboxHandle, 0, sizeof(struct MailboxHandle));
	LIST_INSERT_HEAD(&(e->__fmbhl__), mailboxHandle);
}
/******************************************************************************/

//=====================================================================================//
//============================== REQUIRED FUNCTIONS ===================================//
//=====================================================================================//

/**********************/
/*Kernel IPC Functions*/
/**********************/
int ipc_create_env_mailbox(struct Env *e, uint32 mailboxSize)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [2] ipc_create_env_mailbox
	//Your code is here
	 if (e->myMailBox != NULL)
	 {
		 return E_MB_EXIST;
	 }
	 if (mailboxSize > MB_MAX_MESSAGES || mailboxSize == 0)
	 {
		 return E_MB_INV_REQUEST;
	 }

	struct Mailbox *elsandok=kmalloc(sizeof(struct Mailbox));
	if(elsandok==NULL)
	{
		return E_NO_MEM;
	}
	memset(elsandok, 0, sizeof(struct Mailbox));
	LIST_INIT(&elsandok->messages);

	init_channel(&elsandok->blockedSenders, "mailbox senders");//del
	init_channel(&elsandok->blockedReceivers, "mailbox receivers");//del
	init_kspinlock(&elsandok->lk, "mailbox lock");
	e->myMailBox=elsandok;
	elsandok->ownerID=e->env_id;
	strcpy(elsandok->name, "mail");
	elsandok->msgsCnt = 0;
	elsandok->msgsMaxCnt=mailboxSize;
	//Comment the following line
	//warn("Not Implemented Yet!");
	//Note: this function already called in initialize_environment(...)
	return 0;
}
int ipc_delete_env_mailbox(struct Env *e)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [3] ipc_delete_env_mailbox
	//Your code is here
	if(e->myMailBox==NULL)
	{
		return E_MB_NOT_EXIST;
	}

	struct Mailbox *MB=e->myMailBox;
	acquire_kspinlock(&MB->lk);

	while(!LIST_EMPTY(&MB->messages))
	{
		struct Message *m_sg=LIST_FIRST(&e->myMailBox->messages);
		LIST_REMOVE(&e->myMailBox->messages, m_sg);
		kfree(m_sg);

	}

	struct Env *s = NULL;
	LIST_FOREACH(s, &(MB->blockedSenders.queue), Env)
	{
	    if (s->myMailBox == NULL)
	        continue;

	    struct Message *note = kmalloc(sizeof(struct Message));
	    if (note == NULL)
	        continue;

	    memset(note, 0, sizeof(struct Message));

	    note->type = MSG_SEND_INV_MB;
	    note->senderID = e->env_id;
	    note->receiverID = s->env_id;

	    acquire_kspinlock(&s->myMailBox->lk);
	    LIST_INSERT_TAIL(&s->myMailBox->messages, note);
	    s->myMailBox->msgsCnt++;
	    release_kspinlock(&s->myMailBox->lk);
	}
	wakeup_all(&(MB->blockedSenders));
	MB->ownerID=0;
	MB->msgsCnt=0;
	MB->name[0] = 0;
	MB->msgsMaxCnt=0;
	release_kspinlock(&MB->lk);
	kfree(MB);
	e->myMailBox = NULL;
	return 0;
	//Comment the following line
//	panic("ipc_delete_env_mailbox() is not implemented yet...!!");
}
int ipc_get_mailbox(uint32 mailboxHandle, struct Mailbox **mb, uint8 connectType)
{
	struct Env *myEnv = get_cpu_proc();
	struct MailboxHandle *hmailb = (struct MailboxHandle *)(mailboxHandle | 0x80000000);
	bool bl = 0;
	struct MailboxHandle *hmail;

	acquire_kspinlock(&(myEnv->mailboxHandles.handleslock));
	LIST_FOREACH(hmail, &(myEnv->mailboxHandles.mailbox_handles_list), MailboxHandle)
	{
		if (hmailb == hmail)
		{
			bl = 1;
			break;
		}
	}
	if (!bl)
	{
		release_kspinlock(&(myEnv->mailboxHandles.handleslock));
		return E_MB_NOT_EXIST;
	}
	if (hmail->connectionType != MB_OWNER && hmail->connectionType != connectType)
	{
		release_kspinlock(&(myEnv->mailboxHandles.handleslock));
		if(connectType == MB_OWNER)
		{
			return E_MB_INV_OWNER;
		}
		else
		{
		  return E_MB_INV_REQUEST;
		}
	}
	struct Mailbox *mailbox = (struct Mailbox *)hmail->mailboxVA;
	release_kspinlock(&(myEnv->mailboxHandles.handleslock));

	if (connectType == MB_OWNER)
	{
		if (myEnv->env_id != mailbox->ownerID)
			return E_MB_INV_OWNER;
	}
	else if (connectType == MB_SENDER)
	{
		if (myEnv->env_id != mailbox->ownerID)
		{
			bool marioma = 0;
			acquire_kspinlock(&mailbox->lk);
			for (int i = 0; i < MB_MAX_SENDERS; i++)
			{
				if (mailbox->senders[i] == myEnv->env_id)
				{
					marioma = 1;
					break;
				}
			}
			release_kspinlock(&mailbox->lk);
			if (!marioma)
				return E_MB_INV_REQUEST;
		}
	}
	else if (connectType == MB_RECEIVER)
	{
		if (myEnv->env_id != mailbox->ownerID)
		{
			bool marioma = 0;
			acquire_kspinlock(&mailbox->lk);
			for (int i = 0; i < MB_MAX_RECEIVERS; i++)
			{
				if (mailbox->receivers[i] == myEnv->env_id)
				{
					marioma = 1;
					break;
				}
			}
			release_kspinlock(&mailbox->lk);
			if (!marioma)
				return E_MB_INV_REQUEST;
		}
	}
	*mb = mailbox;
	return 0;
}

/*************************/
/*Kernel IPC System Calls*/
/*************************/
int sys_ipc_send(uint32 destMailboxHandle, struct Message *msg)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [5] sys_ipc_send
	//Your code is here
	struct Mailbox *elsandokkk=NULL;
	if(destMailboxHandle == 0 ){
		 struct Env *El3nwan = NULL;
		 if(envid2env(msg->receiverID,&El3nwan, 0) < 0 || El3nwan->myMailBox == NULL) {
			 return E_MB_NOT_EXIST;
		 }
		 elsandokkk = El3nwan->myMailBox;
	}
	else{
		int elra8m = ipc_get_mailbox(destMailboxHandle,&elsandokkk,MB_SENDER);
		   if(elra8m < 0)
		   { return elra8m;}
		 }
	struct Message *elresala = kmalloc(sizeof(struct Message));
		if(elresala == NULL){
	//		release_kspinlock(&elsandokkk->lk);
			return E_NO_MEM;
		}
	for(int i =0; i< msg->length; i++){
		elresala->data[i] =msg->data[i];
	}
	elresala->receiverID = msg->receiverID;
	elresala->senderID = msg->senderID;
	elresala->length = msg->length;
	elresala->type = msg->type;
	acquire_kspinlock(&elsandokkk->lk);
	while(elsandokkk->msgsCnt == elsandokkk->msgsMaxCnt){
			sleep(&elsandokkk->blockedSenders,&elsandokkk->lk);

		}

	LIST_INSERT_TAIL(&elsandokkk->messages,elresala);
	elsandokkk->msgsCnt++;
	wakeup_one(&elsandokkk->blockedReceivers);
	release_kspinlock(&elsandokkk->lk);
	return 0;
	//Comment the following line

	//	panic("sys_ipc_send() is not implemented yet...!!");

}
int sys_ipc_receive(uint32 srcMailboxHandle, struct Message *msg)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [7] sys_ipc_receive
	//Your code is here
	struct Mailbox *elsandokkk=NULL;
	if(srcMailboxHandle == 0 ){
		 struct Env *El3nwan = get_cpu_proc();
		 if(El3nwan == NULL || El3nwan->myMailBox == NULL) {
			 return E_MB_NOT_EXIST;
		 }
		 elsandokkk = El3nwan->myMailBox;
		}
		else{
			int elra8m = ipc_get_mailbox(srcMailboxHandle,&elsandokkk,MB_RECEIVER);
			   if(elra8m < 0) return elra8m;
			 }
		acquire_kspinlock(&elsandokkk->lk);
			while(elsandokkk->msgsCnt == 0){
				sleep(&elsandokkk->blockedReceivers,&elsandokkk->lk);
//				if (elsandokkk->ownerID == 0) {
//				        release_kspinlock(&elsandokkk->lk);
//				        return E_MB_NOT_EXIST;
//				    }
			}
			struct Message *elresala = LIST_FIRST(&elsandokkk->messages);
			LIST_REMOVE(&elsandokkk->messages,elresala);
			wakeup_one(&elsandokkk->blockedSenders);
			elsandokkk->msgsCnt--;
			if(elsandokkk->msgsCnt == 0){
				wakeup_all(&elsandokkk->blockedSenders);
			}
			for(int i =0; i< elresala->length; i++){
				msg->data[i] =elresala->data[i];
				}
			msg->receiverID = elresala->receiverID;
			msg->senderID = elresala->senderID;
			msg->length = elresala->length;
			msg->type = elresala->type;
			release_kspinlock(&elsandokkk->lk);
			kfree(elresala);

			return 0;
	//Comment the following line
//	panic("sys_ipc_receive() is not implemented yet...!!");

}
int sys_ipc_create_mailbox(char *mailboxName)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [1] sys_ipc_create_mailbox
	//Your code is here
//--------------Allocate a new Mailbox and a new MailboxHandle for the given env
	struct Mailbox *kmx;
	struct Env *myEnv = get_cpu_proc();
	acquire_kspinlock(&mailbox_list_lk);
	LIST_FOREACH(kmx, &mailbox_list, Mailbox)
	{
		if (strcmp(kmx->name, mailboxName) == 0 && kmx->ownerID == myEnv->env_id)
		{
			release_kspinlock(&mailbox_list_lk);
			return E_MB_EXIST;
		}
	}
	if(LIST_SIZE(&mailbox_list)>= MB_MAX_LIST_SIZE)
	{
		release_kspinlock(&mailbox_list_lk);
		return E_MB_LIST_FULL;
	}
	acquire_kspinlock(&(myEnv->mailboxHandles.handleslock));
	struct MailboxHandle *h = allocate_mailbox_handle(myEnv);
	if(h==NULL)
	{
		release_kspinlock(&mailbox_list_lk);
		release_kspinlock(&(myEnv->mailboxHandles.handleslock));
		return E_MB_HANDLES_FULL;
	}
	kmx=kmalloc(sizeof(struct Mailbox));
	if (kmx==NULL)
	{
		free_mailbox_handle(myEnv, h);
		release_kspinlock(&mailbox_list_lk);
		release_kspinlock(&(myEnv->mailboxHandles.handleslock));
		return E_NO_MEM;
	}
//--------------Initialize their fields
	///////////////for mailbox
	kmx->ownerID=myEnv->env_id;
	strlcpy(kmx->name, mailboxName, NAMELEN);
	LIST_INIT(&kmx->messages);
	kmx->msgsCnt = 0;
	kmx->msgsMaxCnt=MB_MAX_MESSAGES;
	for (int i=0;i<MB_MAX_SENDERS; i++)
		kmx->senders[i]=0;
	for (int i=0; i<MB_MAX_RECEIVERS;i++)
		kmx->receivers[i]=0;
	init_channel(&(kmx->blockedSenders), "blocked senders");
	init_channel(&(kmx->blockedReceivers), "blocked receivers");
	init_kspinlock(&(kmx->lk), "mailbox lock");

    //////////////for handle
	h->mailboxVA=(uint32)kmx;
	h->connectionType = MB_OWNER;

//--------------Add each one to the corresponding list (Mailbox at Kernel, MailboxHandle at Env)
	LIST_INSERT_TAIL(&mailbox_list,kmx);
	LIST_INSERT_TAIL(&(myEnv->mailboxHandles.mailbox_handles_list),h);
	release_kspinlock(&(myEnv->mailboxHandles.handleslock));
	release_kspinlock(&mailbox_list_lk);
	return (int)((uint32)h & 0x7FFFFFFF);
	//Comment the following line
//	panic("sys_ipc_create_mailbox() is not implemented yet...!!");
}

int sys_ipc_delete_mailbox(uint32 mailboxHandle)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [2] sys_ipc_delete_mailbox
		//Your code is here
	struct Mailbox *mb;
	struct Env *myEnv = get_cpu_proc();
	int ans = ipc_get_mailbox(mailboxHandle, &mb, MB_OWNER);
	if (ans)
	{
		return ans;
	}
	if (myEnv->env_id != mb->ownerID)
	{
		return E_MB_INV_OWNER;
	}

	uint32 senders[MB_MAX_SENDERS];
	uint32 receivers[MB_MAX_RECEIVERS];

	// Destroy all messages in the queue & copy/clear registered arrays
	acquire_kspinlock(&(mb->lk));
	while (!LIST_EMPTY(&(mb->messages)))
	{
		struct Message *msg = LIST_FIRST(&(mb->messages));
		LIST_REMOVE(&(mb->messages), msg);
		kfree(msg);
	}
	mb->msgsCnt = 0;
	memcpy(senders, mb->senders, sizeof(senders));
	memcpy(receivers, mb->receivers, sizeof(receivers));
	memset(mb->senders, 0, sizeof(mb->senders));
	memset(mb->receivers, 0, sizeof(mb->receivers));
	release_kspinlock(&(mb->lk));

	// Unregister all senders
	for (int i = 0; i < MB_MAX_SENDERS; i++)
	{
		uint32 eid = senders[i];
		if (eid == 0) continue;
		struct Env *proc;
		if (envid2env(eid, &proc, 0)) continue;
		acquire_kspinlock(&(proc->mailboxHandles.handleslock));
		struct MailboxHandle *hdl, *mawgod = NULL;
		LIST_FOREACH(hdl, &(proc->mailboxHandles.mailbox_handles_list), MailboxHandle)
		{
			if (hdl->mailboxVA == (uint32)mb)
			{
				mawgod = hdl;
				break;
			}
		}
		if (mawgod)
		{
			LIST_REMOVE(&(proc->mailboxHandles.mailbox_handles_list), mawgod);
			free_mailbox_handle(proc, mawgod);
		}
		release_kspinlock(&(proc->mailboxHandles.handleslock));
	}

	// Unregister all receivers
	for (int i = 0; i < MB_MAX_RECEIVERS; i++)
	{
		uint32 eid = receivers[i];
		if (eid == 0) continue;
		struct Env *proc;
		if (envid2env(eid, &proc, 0)) continue;
		acquire_kspinlock(&(proc->mailboxHandles.handleslock));
		struct MailboxHandle *hdl, *mawgod = NULL;
		LIST_FOREACH(hdl, &(proc->mailboxHandles.mailbox_handles_list), MailboxHandle)
		{
			if (hdl->mailboxVA == (uint32)mb)
			{
				mawgod = hdl;
				break;
			}
		}
		if (mawgod)
		{
			LIST_REMOVE(&(proc->mailboxHandles.mailbox_handles_list), mawgod);
			free_mailbox_handle(proc, mawgod);
		}
		release_kspinlock(&(proc->mailboxHandles.handleslock));
	}

	// Unregister owner handle
	struct MailboxHandle *hdl, *mawgod = NULL;
	acquire_kspinlock(&myEnv->mailboxHandles.handleslock);
	LIST_FOREACH(hdl, &myEnv->mailboxHandles.mailbox_handles_list, MailboxHandle)
	{
		if (hdl->mailboxVA == (uint32)mb)
		{
			mawgod = hdl;
			break;
		}
	}
	if (mawgod)
	{
		LIST_REMOVE(&myEnv->mailboxHandles.mailbox_handles_list, mawgod);
		free_mailbox_handle(myEnv, mawgod);
	}
	release_kspinlock(&myEnv->mailboxHandles.handleslock);

	// Send MSG_SEND_INV_MB to all blocked senders
	acquire_kspinlock(&ProcessQueues.qlock);
	int elhagmsend = queue_size(&(mb->blockedSenders.queue));
	release_kspinlock(&ProcessQueues.qlock);
	for (int i = 0; i < elhagmsend; i++)
	{
		acquire_kspinlock(&ProcessQueues.qlock);
		struct Env *elproc = dequeue(&(mb->blockedSenders.queue));
		release_kspinlock(&ProcessQueues.qlock);
		if (elproc == NULL) break;

		struct Mailbox *lmailB = elproc->myMailBox;
		struct Message *resala = kmalloc(sizeof(struct Message));
		if (lmailB != NULL && resala != NULL)
		{
			memset(resala, 0, sizeof(struct Message));
			resala->senderID = myEnv->env_id;
			resala->receiverID = elproc->env_id;
			resala->type = MSG_SEND_INV_MB;
			resala->length = 0;

			acquire_kspinlock(&lmailB->lk);
			LIST_INSERT_TAIL(&lmailB->messages, resala);
			lmailB->msgsCnt++;
			wakeup_one(&lmailB->blockedReceivers);
			release_kspinlock(&lmailB->lk);
		}
		else if (resala != NULL)
		{
			kfree(resala);
		}
		acquire_kspinlock(&ProcessQueues.qlock);
		enqueue(&(mb->blockedSenders.queue), elproc);
		release_kspinlock(&ProcessQueues.qlock);
	}

	// Send MSG_RCV_INV_MB to all blocked receivers
	acquire_kspinlock(&ProcessQueues.qlock);
	int elhagmsrec = queue_size(&(mb->blockedReceivers.queue));
	release_kspinlock(&ProcessQueues.qlock);
	for (int i = 0; i < elhagmsrec; i++)
	{
		acquire_kspinlock(&ProcessQueues.qlock);
		struct Env *elproc = dequeue(&(mb->blockedReceivers.queue));
		release_kspinlock(&ProcessQueues.qlock);
		if (elproc == NULL) break;

		struct Mailbox *lmailB = elproc->myMailBox;
		struct Message *resala = kmalloc(sizeof(struct Message));
		if (lmailB != NULL && resala != NULL)
		{
			memset(resala, 0, sizeof(struct Message));
			resala->senderID = myEnv->env_id;
			resala->receiverID = elproc->env_id;
			resala->type = MSG_RCV_INV_MB;
			resala->length = 0;

			acquire_kspinlock(&lmailB->lk);
			LIST_INSERT_TAIL(&lmailB->messages, resala);
			lmailB->msgsCnt++;
			wakeup_one(&lmailB->blockedReceivers);
			release_kspinlock(&lmailB->lk);
		}
		else if (resala != NULL)
		{
			kfree(resala);
		}
		acquire_kspinlock(&ProcessQueues.qlock);
		enqueue(&(mb->blockedReceivers.queue), elproc);
		release_kspinlock(&ProcessQueues.qlock);
	}

	// Awaken all blocked senders and receivers
	wakeup_all(&(mb->blockedSenders));
	wakeup_all(&(mb->blockedReceivers));

	// Remove mailbox from the list & reset its members
	acquire_kspinlock(&mailbox_list_lk);
	LIST_REMOVE(&mailbox_list, mb);
	release_kspinlock(&mailbox_list_lk);

	mb->ownerID = 0;
	mb->msgsMaxCnt = 0;
	memset(mb->name, 0, NAMELEN);

	kfree(mb);
	return 0;
}

int sys_ipc_connect(uint32 ownerID, char *mailboxName, uint8 connectType)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [3] sys_ipc_connect
	//Your code is here
	struct Mailbox *boks, *myboks = NULL;
	struct Env *myEnv = get_cpu_proc();
	acquire_kspinlock(&mailbox_list_lk);
	LIST_FOREACH(boks, &mailbox_list, Mailbox)
	{
		if (strcmp(boks->name, mailboxName) == 0 && boks->ownerID == ownerID)
		{
			myboks = boks;
			break;
		}
	}
	if (myboks == NULL)
	{
		release_kspinlock(&mailbox_list_lk);
		return E_MB_NOT_EXIST;
	}
	if (myEnv->env_id == myboks->ownerID)
	{
		release_kspinlock(&mailbox_list_lk);
		return E_MB_INV_REQUEST;
	}
	acquire_kspinlock(&(myEnv->mailboxHandles.handleslock));
	if (LIST_SIZE(&(myEnv->mailboxHandles.mailbox_handles_list)) >= MB_MAX_HANDLES)
	{
		release_kspinlock(&mailbox_list_lk);
		release_kspinlock(&(myEnv->mailboxHandles.handleslock));
		return E_MB_HANDLES_FULL;
	}

	struct MailboxHandle *nick_name = allocate_mailbox_handle(myEnv);
	if (nick_name == NULL)
	{
		release_kspinlock(&mailbox_list_lk);
		release_kspinlock(&(myEnv->mailboxHandles.handleslock));
		return E_MB_HANDLES_FULL;
	}

	// Register the env in the corresponding array of mailbox (according to connectType)
	int marioma = -1;
	acquire_kspinlock(&myboks->lk);

	for (int i = 0; i < MB_MAX_SENDERS; i++)
	{
		if (myboks->senders[i] == myEnv->env_id)
		{
			marioma = -2;
			break;
		}
	}
	if (marioma != -2)
	{
		for (int i = 0; i < MB_MAX_RECEIVERS; i++)
		{
			if (myboks->receivers[i] == myEnv->env_id)
			{
				marioma = -2;
				break;
			}
		}
	}

	if (marioma != -2)
	{
		if (connectType == MB_SENDER)
		{
			for (int i = 0; i < MB_MAX_SENDERS; i++)
			{
				if (myboks->senders[i] == 0)
				{
					marioma = i;
					myboks->senders[i] = myEnv->env_id;
					break;
				}
			}
		}
		else if (connectType == MB_RECEIVER)
		{
			for (int i = 0; i < MB_MAX_RECEIVERS; i++)
			{
				if (myboks->receivers[i] == 0)
				{
					marioma = i;
					myboks->receivers[i] = myEnv->env_id;
					break;
				}
			}
		}
		else
		{
			marioma = -3;
		}
	}

	if (marioma < 0)
	{
		release_kspinlock(&myboks->lk);
		free_mailbox_handle(myEnv, nick_name);
		release_kspinlock(&(myEnv->mailboxHandles.handleslock));
		release_kspinlock(&mailbox_list_lk);
		if (marioma == -1) return E_MB_LIST_FULL;
		if (marioma == -2) return E_MB_ENV_CONNECTED;
		return E_MB_INV_REQUEST;
	}

	// Register the mailbox (its VA) and connection type in the list of handles of the current env
	nick_name->connectionType = connectType;
	nick_name->mailboxVA = (uint32)myboks;
	LIST_INSERT_TAIL(&(myEnv->mailboxHandles.mailbox_handles_list), nick_name);
	release_kspinlock(&myboks->lk);
	release_kspinlock(&(myEnv->mailboxHandles.handleslock));
	release_kspinlock(&mailbox_list_lk);
	return (int)((uint32)nick_name & 0x7FFFFFFF);
}

int sys_ipc_disconnect(uint32 mailboxHandle)
	{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [4] sys_ipc_disconnect
		//Your code is here
		struct Env *myEnv = get_cpu_proc();
		struct Mailbox *mailboks;
		struct MailboxHandle *anyName = (struct MailboxHandle *)(mailboxHandle | 0x80000000);
		struct MailboxHandle *hdl, *mawgod = NULL;

		acquire_kspinlock(&myEnv->mailboxHandles.handleslock);
		LIST_FOREACH(hdl, &myEnv->mailboxHandles.mailbox_handles_list, MailboxHandle)
		{
			if (hdl == anyName)
			{
				mawgod = hdl;
				break;
			}
		}
		if (mawgod == NULL)
		{
			release_kspinlock(&myEnv->mailboxHandles.handleslock);
			return E_MB_NOT_EXIST;
		}
		uint8 tp = anyName->connectionType;
		release_kspinlock(&myEnv->mailboxHandles.handleslock);

		if (tp == MB_OWNER)
		{
			return E_MB_INV_REQUEST;
		}

		int ans = ipc_get_mailbox(mailboxHandle, &mailboks, tp);
		if (ans < 0)
		{
			return ans;
		}

		bool marioma = 0;
		acquire_kspinlock(&mailboks->lk);
		if (tp == MB_SENDER)
		{
			for (int i = 0; i < MB_MAX_SENDERS; i++)
			{
				if (mailboks->senders[i] == myEnv->env_id)
				{
					marioma = 1;
					mailboks->senders[i] = 0;
					break;
				}
			}
		}
		else if (tp == MB_RECEIVER)
		{
			for (int i = 0; i < MB_MAX_RECEIVERS; i++)
			{
				if (mailboks->receivers[i] == myEnv->env_id)
				{
					marioma = 1;
					mailboks->receivers[i] = 0;
					break;
				}
			}
		}
		release_kspinlock(&mailboks->lk);
		if (!marioma)
		{
			return E_MB_INV_REQUEST;
		}

		acquire_kspinlock(&(myEnv->mailboxHandles.handleslock));
		LIST_REMOVE(&myEnv->mailboxHandles.mailbox_handles_list, anyName);
		free_mailbox_handle(myEnv, anyName);
		release_kspinlock(&(myEnv->mailboxHandles.handleslock));
		return 0;
	}

int sys_ipc_broadcast(uint32 destMailboxHandle, struct Message *msg)
	{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [7] sys_ipc_broadcast
		//Your code is here
		struct Env *myEnv = get_cpu_proc();
		if (msg == NULL || msg->length > MSG_MAX_SIZE)
		{
			return E_MB_INV_REQUEST;
		}

		struct Mailbox *mailboks = NULL;
		int ans = ipc_get_mailbox(destMailboxHandle, &mailboks, MB_SENDER);
		if (ans < 0)
		{
			return ans;
		}

		uint32 receivers[MB_MAX_RECEIVERS];
		acquire_kspinlock(&(mailboks->lk));
		memcpy(receivers, mailboks->receivers, sizeof(receivers));
		release_kspinlock(&(mailboks->lk));

		int fashal = 0;
		for (int i = 0; i < MB_MAX_RECEIVERS; i++)
		{
			int i_proc_d = receivers[i];
			if (i_proc_d == 0) continue;
			struct Env *amaliya = NULL;
			int abc = envid2env(i_proc_d, &amaliya, 0);
			if (abc != 0 || amaliya->myMailBox == NULL)
			{
				fashal++;
				continue;
			}

			struct Message *resala = kmalloc(sizeof(struct Message));
			if (resala == NULL)
			{
				fashal++;
				continue;
			}
			memset(resala, 0, sizeof(struct Message));
			memcpy(resala->data, msg->data, msg->length);
			resala->length = msg->length;
			resala->type = msg->type;
			resala->senderID = myEnv->env_id;
			resala->receiverID = amaliya->env_id;

			acquire_kspinlock(&(amaliya->myMailBox->lk));
			if (amaliya->myMailBox->msgsCnt >= amaliya->myMailBox->msgsMaxCnt)
			{
				release_kspinlock(&(amaliya->myMailBox->lk));
				kfree(resala);
				fashal++;
				continue;
			}
			LIST_INSERT_TAIL(&(amaliya->myMailBox->messages), resala);
			amaliya->myMailBox->msgsCnt++;
			wakeup_one(&(amaliya->myMailBox->blockedReceivers));
			release_kspinlock(&(amaliya->myMailBox->lk));
		}
		return fashal;
	}
